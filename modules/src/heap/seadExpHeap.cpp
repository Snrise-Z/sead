#include <heap/seadExpHeap.h>

#include <math/seadMathCalcCommon.h>
#include <prim/seadPtrUtil.h>
#include <prim/seadScopedLock.h>
#include <stream/seadStream.h>

#include <cstring>
#include <new>

namespace sead
{
namespace
{
constexpr u16 cHeapCheckTag_Free = 0xFFFF;
}  // namespace

void ExpHeap::free(void* ptr)
{
    freeBlockAndGetAllocatableSize(ptr, 8);
}

uintptr_t ExpHeap::getStartAddress() const
{
    return reinterpret_cast<uintptr_t>(mStart);
}

uintptr_t ExpHeap::getEndAddress() const
{
    return reinterpret_cast<uintptr_t>(mStart) + mSize;
}

size_t ExpHeap::getSize() const
{
    return mSize;
}

s32 ExpHeap::compareMemBlockAddr_(const MemBlock* a, const MemBlock* b)
{
    // Free blocks are ordered by address; report -1/1 for the less/greater comparison.
    const intptr_t diff = PtrUtil::diff(a, b);
    return (static_cast<s32>(diff) >> 31) | 1;
}

size_t ExpHeap::getFreeSize() const
{
    ConditionalScopedLock<CriticalSection> lock(const_cast<CriticalSection*>(&mCS),
                                                isLockEnabled());

    size_t size = 0;
    for (auto it = mFreeList.begin(); it != mFreeList.end(); ++it)
        size += it->mSize;

    return size;
}

// NON_MATCHING: codegen only: the alignment-fit bound is formed with an equivalent expression
// and the small/large alignment branches are laid out in the opposite order.
size_t ExpHeap::getMaxAllocatableSize(int alignment) const
{
    const s32 abs_alignment = Mathi::abs(alignment);
    if ((abs_alignment & (abs_alignment - 1)) != 0)
        return 0;

    ConditionalScopedLock<CriticalSection> lock(const_cast<CriticalSection*>(&mCS),
                                                isLockEnabled());

    MemBlock* best = nullptr;

    if (abs_alignment <= 8)
    {
        for (auto it = mFreeList.begin(); it != mFreeList.end(); ++it)
        {
            if (it->mSize > 7 && (best == nullptr || best->mSize < it->mSize))
                best = &*it;
        }

        if (best == nullptr)
            return 0;

        return best->mSize;
    }

    const u32 mask = static_cast<u32>(abs_alignment) - 1;
    for (auto it = mFreeList.begin(); it != mFreeList.end(); ++it)
    {
        const uintptr_t base = reinterpret_cast<uintptr_t>(&*it) + it->mOffset;
        const uintptr_t aligned = (base + mask + sizeof(MemBlock)) & ~static_cast<uintptr_t>(mask);
        if (it->mSize > 7 && static_cast<uintptr_t>(-0x18 - base) + aligned <= it->mSize &&
            (best == nullptr || best->mSize < it->mSize))
        {
            best = &*it;
        }
    }

    if (best == nullptr)
        return 0;

    const uintptr_t user_base =
        reinterpret_cast<uintptr_t>(best) + best->mOffset + sizeof(MemBlock);
    const uintptr_t aligned = (user_base + mask) & ~static_cast<uintptr_t>(mask);
    return best->mSize - (aligned - user_base);
}

size_t ExpHeap::getAllocatedSize(void* ptr)
{
    if (!isInclude(ptr))
        return 0;

    return MemBlock::FindManageArea(ptr)->mSize;
}

// NON_MATCHING: codegen only: the tail allocation and the free-list walk keep their pointers in
// different registers and schedule the split stores differently; the logic is identical.
MemBlock* ExpHeap::findFreeMemBlockFromHead_(size_t size, FindMode find_mode) const
{
    const s32 alignment = static_cast<s32>(find_mode);
    MemBlockList& free_list = const_cast<MemBlockList&>(mFreeList);
    MemBlockList& use_list = const_cast<MemBlockList&>(mUseList);
    MemBlock* block =
        findFreeMemBlockFromTail_(size, alignment, static_cast<FindMode>(mAllocMode.mValue));
    if (block == nullptr)
        return nullptr;

    const u32 mask = static_cast<u32>(alignment) - 1;
    const uintptr_t base = reinterpret_cast<uintptr_t>(block) + sizeof(MemBlock);
    const size_t alloc_size = ((base - size + block->mOffset + block->mSize) & mask) + size;
    const size_t remaining = block->mSize - alloc_size;

    MemBlock* result = block;
    if (remaining >= sizeof(MemBlock) + 1)
    {
        block->mSize = remaining - sizeof(MemBlock);
        result =
            reinterpret_cast<MemBlock*>(reinterpret_cast<u8*>(block) + remaining + block->mOffset);
        result->mHeapCheckTag = 0;
        result->mOffset = 0;
        result->mListNode.init_();
        result->mSize = alloc_size;
    }
    else
    {
        block->mOffset = static_cast<u16>(remaining);
        if (static_cast<u16>(remaining) != 0)
            *reinterpret_cast<uintptr_t*>(reinterpret_cast<u8*>(block) + remaining +
                                          sizeof(MemBlock) - sizeof(uintptr_t)) =
                reinterpret_cast<uintptr_t>(block) + 1;
        block->mSize = alloc_size;
        free_list.erase(block);
    }

    if (mDirection == cHeapDirection_Forward)
        use_list.pushBack(result);
    else
        use_list.pushFront(result);

    return result;
}

// NON_MATCHING: codegen only: clang folds the two best-fit search loops into one shared loop
// because their mode test is loop-invariant, and allocates registers differently.
MemBlock* ExpHeap::findFreeMemBlockFromHead_(size_t size, s32 alignment, FindMode find_mode) const
{
    MemBlockList::iterator it = mFreeList.begin();
    const MemBlockList::iterator end = mFreeList.end();
    if (it == end)
        return nullptr;

    const uintptr_t mask = static_cast<u32>(alignment) - 1;
    const uintptr_t inv_mask = ~mask;

    if (find_mode == FindMode::FirstFit)
    {
        do
        {
            MemBlock* block = &*it;
            if (block->mSize >= size)
            {
                const uintptr_t user_base =
                    reinterpret_cast<uintptr_t>(block) + block->mOffset + sizeof(MemBlock);
                const uintptr_t aligned = (user_base + mask) & inv_mask;
                if (block->mSize >= (size - user_base) + aligned)
                    return block;
            }
            ++it;
        } while (it != end);
        return nullptr;
    }

    MemBlock* best = nullptr;
    if (find_mode == FindMode::FromFreeList)
    {
        do
        {
            MemBlock* block = &*it;
            if (block->mSize >= size)
            {
                const uintptr_t user_base =
                    reinterpret_cast<uintptr_t>(block) + block->mOffset + sizeof(MemBlock);
                const uintptr_t aligned = (user_base + mask) & inv_mask;
                if ((size - user_base) + aligned <= block->mSize &&
                    (best == nullptr || best->mSize > block->mSize))
                    best = block;
            }
            ++it;
        } while (it != end);
        return best;
    }

    do
    {
        MemBlock* block = &*it;
        if (block->mSize >= size)
        {
            const uintptr_t user_base =
                reinterpret_cast<uintptr_t>(block) + block->mOffset + sizeof(MemBlock);
            const uintptr_t aligned = (user_base + mask) & inv_mask;
            if ((size - user_base) + aligned <= block->mSize &&
                (best == nullptr || best->mSize > block->mSize))
                best = block;
        }
        ++it;
    } while (it != end);

    return best;
}

// NON_MATCHING: codegen only: register allocation and instruction scheduling differ; the search
// order and results are identical.
MemBlock* ExpHeap::findFreeMemBlockFromTail_(size_t size, FindMode find_mode) const
{
    if (mFreeList.size() < 1)
        return nullptr;

    MemBlock* block = mFreeList.back();
    if (block == nullptr)
        return nullptr;

    if (find_mode == FindMode::FromFreeList)
    {
        MemBlock* best = nullptr;
        do
        {
            if (size <= block->mSize && (best == nullptr || best->mSize > block->mSize))
                best = block;
            block = mFreeList.prev(block);
        } while (block != nullptr);
        return best;
    }
    else if (find_mode == FindMode::FirstFit)
    {
        do
        {
            if (size <= block->mSize)
                return block;
            block = mFreeList.prev(block);
        } while (block != nullptr);
        return nullptr;
    }

    MemBlock* best = nullptr;
    do
    {
        if (size <= block->mSize &&
            (best == nullptr ||
             (find_mode == FindMode::ByIteratingMemBlock && best->mSize > block->mSize)))
            best = block;
        block = mFreeList.prev(block);
    } while (block != nullptr);
    return best;
}

// NON_MATCHING: codegen only: clang folds the two best-fit search loops into one shared loop
// because their mode test is loop-invariant, and allocates registers differently.
MemBlock* ExpHeap::findFreeMemBlockFromTail_(size_t size, s32 alignment, FindMode find_mode) const
{
    if (mFreeList.size() < 1)
        return nullptr;

    MemBlock* block = mFreeList.back();
    if (block == nullptr)
        return nullptr;

    const uintptr_t mask = static_cast<u32>(alignment) - 1;
    const uintptr_t inv_mask = ~mask;

    if (find_mode == FindMode::FromFreeList)
    {
        MemBlock* best = nullptr;
        do
        {
            if (block->mSize >= size)
            {
                const uintptr_t user_base =
                    reinterpret_cast<uintptr_t>(block) + block->mOffset + sizeof(MemBlock);
                const uintptr_t aligned = (user_base + mask) & inv_mask;
                if ((size - user_base) + aligned <= block->mSize &&
                    (best == nullptr || best->mSize > block->mSize))
                    best = block;
            }
            block = mFreeList.prev(block);
        } while (block != nullptr);
        return best;
    }
    else if (find_mode == FindMode::FirstFit)
    {
        do
        {
            if (block->mSize >= size)
            {
                const uintptr_t user_base =
                    reinterpret_cast<uintptr_t>(block) + block->mOffset + sizeof(MemBlock);
                const uintptr_t aligned = (user_base + mask) & inv_mask;
                if ((size - user_base) + aligned <= block->mSize)
                    return block;
            }
            block = mFreeList.prev(block);
        } while (block != nullptr);
        return nullptr;
    }

    MemBlock* best = nullptr;
    do
    {
        if (block->mSize >= size)
        {
            const uintptr_t user_base =
                reinterpret_cast<uintptr_t>(block) + block->mOffset + sizeof(MemBlock);
            const uintptr_t aligned = (user_base + mask) & inv_mask;
            if ((size - user_base) + aligned <= block->mSize &&
                (best == nullptr || best->mSize > block->mSize))
                best = block;
        }
        block = mFreeList.prev(block);
    } while (block != nullptr);
    return best;
}

// NON_MATCHING: codegen only: the padding bound/test is evaluated as a shift test rather than a
// compare and the split stores are scheduled differently; the logic is identical.
MemBlock* ExpHeap::allocFromHead_(size_t size, s32 alignment)
{
    MemBlock* block =
        findFreeMemBlockFromHead_(size, alignment, static_cast<FindMode>(mAllocMode.mValue));
    if (block == nullptr)
        return nullptr;

    MemBlock* next_block = mFreeList.next(block);

    const u32 mask = static_cast<u32>(alignment) - 1;
    const uintptr_t user_base =
        reinterpret_cast<uintptr_t>(block) + block->mOffset + sizeof(MemBlock);
    const size_t padding = ((user_base + mask) & ~static_cast<uintptr_t>(mask)) - user_base;

    const size_t block_size = block->mSize;
    if (padding >= 0x10000)
    {
        block->mOffset = 0;
        block->mSize = padding - sizeof(MemBlock);
        block = reinterpret_cast<MemBlock*>(reinterpret_cast<u8*>(block) + padding);
        block->mHeapCheckTag = 0;
        block->mOffset = 0;
        block->mListNode.init_();
        block->mSize = size;
    }
    else
    {
        block->mOffset = static_cast<u16>(padding);
        if (padding != 0)
            *reinterpret_cast<uintptr_t*>(user_base + padding - sizeof(uintptr_t)) =
                reinterpret_cast<uintptr_t>(block) + 1;
        block->mSize = size;
        mFreeList.erase(block);
    }

    const size_t remaining = block_size - size - padding;

    if (mDirection == cHeapDirection_Forward)
        mUseList.pushBack(block);
    else
        mUseList.pushFront(block);

    if (remaining >= sizeof(MemBlock) + 1)
    {
        MemBlock* free_block = reinterpret_cast<MemBlock*>(
            reinterpret_cast<u8*>(block) + sizeof(MemBlock) + block->mOffset + size);
        free_block->mListNode.init_();
        free_block->mHeapCheckTag = cHeapCheckTag_Free;
        free_block->mOffset = 0;
        free_block->mSize = remaining - sizeof(MemBlock);

        if (next_block != nullptr)
            mFreeList.insertBefore(next_block, free_block);
        else
            mFreeList.pushBack(free_block);
    }
    else if (remaining != 0)
    {
        block->mSize = remaining + size;
    }

    return block;
}

MemBlock* ExpHeap::allocFromTail_(size_t size)
{
    MemBlock* block = findFreeMemBlockFromTail_(size, static_cast<FindMode>(mAllocMode.mValue));
    if (block == nullptr)
        return nullptr;

    const size_t remaining = block->mSize - size;
    if (remaining >= sizeof(MemBlock) + 1)
    {
        block->mSize = remaining - sizeof(MemBlock);
        block =
            reinterpret_cast<MemBlock*>(reinterpret_cast<u8*>(block) + remaining + block->mOffset);
        block->mHeapCheckTag = 0;
        block->mOffset = 0;
        block->mListNode.init_();
        block->mSize = size;

        if (mDirection == cHeapDirection_Forward)
            mUseList.pushBack(block);
        else
            mUseList.pushFront(block);
    }
    else
    {
        mFreeList.erase(block);

        if (mDirection == cHeapDirection_Forward)
            mUseList.pushBack(block);
        else
            mUseList.pushFront(block);
    }

    return block;
}

// NON_MATCHING: codegen only: register allocation and the basic-block layout of the free-list
// merge paths differ; the coalescing decisions are identical.
void ExpHeap::pushToFreeList_(MemBlock* block)
{
    MemBlock* free_before = nullptr;
    MemBlock* free_after = nullptr;

    bool use_free_list;
    if (mFindFreeBlockMode == FindFreeBlockMode::FromFreeList)
        use_free_list = true;
    else if (mFindFreeBlockMode == FindFreeBlockMode::ByIteratingMemBlock)
        use_free_list = mFreeList.size() < 2;
    else
        use_free_list = mFreeList.size() * 3 <= mUseList.size() + 3;

    bool append_to_back = false;

    if (use_free_list)
    {
        for (MemBlock* cur = mFreeList.front(); cur != nullptr; cur = mFreeList.next(cur))
        {
            if (block < cur)
            {
                free_after = cur;
                break;
            }
            free_before = cur;
        }
        if (free_after == nullptr)
            append_to_back = true;
    }
    else
    {
        const uintptr_t area_end =
            reinterpret_cast<uintptr_t>(mStart) +
            (mDirection == cHeapDirection_Forward ? mSize : mSize - sizeof(ExpHeap));

        MemBlock* cur = block;
        for (;;)
        {
            MemBlock* next = reinterpret_cast<MemBlock*>(
                reinterpret_cast<u8*>(cur) + sizeof(MemBlock) + cur->mOffset + cur->mSize);
            if (reinterpret_cast<uintptr_t>(next) >= area_end)
            {
                append_to_back = true;
                break;
            }
            if (next->mHeapCheckTag == cHeapCheckTag_Free)
            {
                free_after = next;
                free_before = mFreeList.prev(free_after);
                break;
            }
            cur = next;
        }
    }

    if (append_to_back)
    {
        MemBlock* back = mFreeList.back();
        if (back != nullptr &&
            reinterpret_cast<MemBlock*>(reinterpret_cast<u8*>(back) + sizeof(MemBlock) +
                                        back->mOffset + back->mSize) == block)
        {
            back->mSize += block->mOffset + block->mSize + sizeof(MemBlock);
            return;
        }

        block->mHeapCheckTag = cHeapCheckTag_Free;
        mFreeList.pushBack(block);
        return;
    }

    bool merged_before = false;
    if (free_before != nullptr &&
        reinterpret_cast<MemBlock*>(reinterpret_cast<u8*>(free_before) + sizeof(MemBlock) +
                                    free_before->mOffset + free_before->mSize) == block)
    {
        free_before->mSize += block->mOffset + block->mSize + sizeof(MemBlock);
        merged_before = true;
        block = free_before;
    }

    if (reinterpret_cast<MemBlock*>(reinterpret_cast<u8*>(block) + sizeof(MemBlock) +
                                    block->mOffset + block->mSize) == free_after)
    {
        if (!merged_before)
        {
            block->mHeapCheckTag = cHeapCheckTag_Free;
            mFreeList.insertBefore(free_after, block);
        }
        block->mSize += free_after->mOffset + free_after->mSize + sizeof(MemBlock);
        mFreeList.erase(free_after);
        return;
    }

    if (merged_before)
        return;

    block->mHeapCheckTag = cHeapCheckTag_Free;
    mFreeList.insertBefore(free_after, block);
}

// NON_MATCHING: codegen only: register allocation and the order of the block-header stores differ;
// the split arithmetic is identical.
void* ExpHeap::resizeFront(void* ptr, size_t size)
{
    if (!isInclude(ptr))
        return nullptr;

    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    MemBlock* block = MemBlock::FindManageArea(ptr);

    const size_t old_size = block->mSize;
    const size_t new_size = (size + 7) & ~static_cast<size_t>(7);
    if (old_size < new_size)
        return nullptr;

    const size_t diff = old_size - new_size;
    MemBlock* result = block;
    if (diff != 0)
    {
        const size_t total = (sizeof(MemBlock) - new_size) + old_size + block->mOffset;
        const size_t split_offset = total - sizeof(MemBlock);
        if (split_offset < sizeof(MemBlock))
        {
            const size_t offset = diff + block->mOffset;
            block->mOffset = static_cast<u16>(offset);
            if (static_cast<u16>(offset) != 0)
                *reinterpret_cast<uintptr_t*>(reinterpret_cast<u8*>(block) + offset +
                                              sizeof(MemBlock) - sizeof(uintptr_t)) =
                    reinterpret_cast<uintptr_t>(block) + 1;
        }
        else
        {
            result = reinterpret_cast<MemBlock*>(reinterpret_cast<u8*>(block) + split_offset);
            result->mListNode.init_();
            result->mHeapCheckTag = 0;
            result->mOffset = 0;
            result->mSize = new_size;
            result->mHeapCheckTag = mHeapCheckTag;

            if (mDirection == cHeapDirection_Forward)
                mUseList.pushBack(result);
            else
                mUseList.pushFront(result);

            mUseList.erase(block);
            block->mSize = split_offset - sizeof(MemBlock);
            block->mOffset = 0;
            pushToFreeList_(block);
        }
    }

    return reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(result) + result->mOffset +
                                   sizeof(MemBlock));
}

// NON_MATCHING: codegen only: the zero/size tests are fused into one comparison and the header
// stores are scheduled differently; the shrink arithmetic is identical.
void* ExpHeap::resizeBack(void* ptr, size_t size)
{
    if (!isInclude(ptr))
        return nullptr;

    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    MemBlock* block = MemBlock::FindManageArea(ptr);

    const size_t old_size = block->mSize;
    const size_t new_size = (size + 7) & ~static_cast<size_t>(7);
    if (old_size < new_size)
        return nullptr;

    const size_t diff = old_size - new_size;
    if (diff != 0)
    {
        if (diff >= sizeof(MemBlock))
        {
            block->mSize = new_size;

            MemBlock* free_block = reinterpret_cast<MemBlock*>(
                reinterpret_cast<u8*>(block) + new_size + block->mOffset + sizeof(MemBlock));
            free_block->mListNode.init_();
            free_block->mHeapCheckTag = 0;
            free_block->mOffset = 0;
            free_block->mSize = diff - sizeof(MemBlock);

            pushToFreeList_(free_block);
        }
    }

    return reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(block) + block->mOffset +
                                   sizeof(MemBlock));
}

// NON_MATCHING: codegen only: register allocation and the branch layout differ; the realloc
// decisions and copies are identical.
void* ExpHeap::tryRealloc(void* ptr, size_t size, s32 alignment)
{
    if (ptr == nullptr)
        return tryAlloc(size, alignment);

    if (size == 0)
    {
        free(ptr);
        return nullptr;
    }

    if (!isInclude(ptr))
        return nullptr;

    if (alignment < 0)
        return nullptr;

    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    MemBlock* block = MemBlock::FindManageArea(ptr);
    const size_t old_size = block->mSize;
    const size_t new_size = (size + 7) & ~static_cast<size_t>(7);
    const size_t diff = old_size - new_size;

    void* user_ptr = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(block) + block->mOffset +
                                             sizeof(MemBlock));

    if (old_size < new_size)
    {
        const s32 alloc_alignment = alignment != 0 ? alignment : 8;
        void* new_ptr = tryAlloc(new_size, alloc_alignment);
        if (new_ptr == nullptr)
            return nullptr;

        memcpy(new_ptr, user_ptr, old_size);
        free(ptr);
        return new_ptr;
    }

    if (diff == 0)
    {
        if (alignment != 0 && reinterpret_cast<uintptr_t>(user_ptr) & (alignment - 1))
        {
            void* new_ptr = tryAlloc(new_size, alignment);
            if (new_ptr == nullptr)
                return nullptr;

            memcpy(new_ptr, user_ptr, new_size);
            free(ptr);
            return new_ptr;
        }
        return user_ptr;
    }

    // Shrinking; the alignment of the existing block has to be preserved.
    if (alignment != 0 && reinterpret_cast<uintptr_t>(user_ptr) & (alignment - 1))
    {
        void* new_ptr = tryAlloc(new_size, alignment);
        if (new_ptr == nullptr)
            return nullptr;

        memcpy(new_ptr, user_ptr, new_size);
        free(ptr);
        return new_ptr;
    }

    if (diff > sizeof(MemBlock) - 1)
    {
        block->mSize = new_size;
        MemBlock* free_block = reinterpret_cast<MemBlock*>(
            reinterpret_cast<u8*>(block) + sizeof(MemBlock) + block->mOffset + new_size);
        free_block->mListNode.init_();
        free_block->mHeapCheckTag = 0;
        free_block->mOffset = 0;
        free_block->mSize = diff - sizeof(MemBlock);
        pushToFreeList_(free_block);
    }

    return user_ptr;
}

bool ExpHeap::isEmpty() const
{
    return this->mUseList.size() == 0;
}

bool ExpHeap::isFreeable() const
{
    return true;
}

bool ExpHeap::isResizable() const
{
    return true;
}

bool ExpHeap::isAdjustable() const
{
    return true;
}

void ExpHeap::dumpYAML(WriteStream& stream, int level) const
{
    ConditionalScopedLock<CriticalSection> lock(const_cast<CriticalSection*>(&mCS),
                                                isLockEnabled());

    Heap::dumpYAML(stream, level);

    FixedSafeString<128> string("");

    if (level > 0)
        string.append(' ', level);
    string.appendWithFormat("  heap_type: ExpHeap\n");
    stream.writeDecorationText(string);
    string.clear();

    if (level > 0)
        string.append(' ', level);
    string.appendWithFormat("  alloc_mode: %s\n",
                            getAllocMode() == AllocMode::FirstFit ? "First Fit" : "Best Fit");
    stream.writeDecorationText(string);
    string.clear();

    if (level > 0)
        string.append(' ', level);

    const char* find_free_block_mode_text;
    switch (mFindFreeBlockMode)
    {
    case FindFreeBlockMode::Auto:
        find_free_block_mode_text = "Auto";
        break;
    case FindFreeBlockMode::FromFreeList:
        find_free_block_mode_text = "From FreeList";
        break;
    case FindFreeBlockMode::ByIteratingMemBlock:
        find_free_block_mode_text = "By Iterating MemBlock";
        break;
    default:
        find_free_block_mode_text = SafeString::cEmptyString.cstr();
        break;
    }

    string.appendWithFormat("  find_free_block_mode: %s\n", find_free_block_mode_text);
    stream.writeDecorationText(string);
    string.clear();

    if (level > 0)
        string.append(' ', level);
    string.appendWithFormat("  use_list_size: %d\n", mUseList.size());
    stream.writeDecorationText(string);
    string.clear();

    if (level > 0)
        string.append(' ', level);
    string.appendWithFormat("  free_list_size: %d\n", mFreeList.size());
    stream.writeDecorationText(string);
}

void ExpHeap::dump() const
{
    ConditionalScopedLock<CriticalSection> lock(const_cast<CriticalSection*>(&mCS),
                                                isLockEnabled());
    {
        ConditionalScopedLock<CriticalSection> use_list_lock(const_cast<CriticalSection*>(&mCS),
                                                             isLockEnabled());
        for (MemBlock& block : mUseList)
        {
            (void)block;
        }
    }
    {
        ConditionalScopedLock<CriticalSection> free_list_lock(const_cast<CriticalSection*>(&mCS),
                                                              isLockEnabled());
        for (MemBlock& block : mFreeList)
        {
            (void)block;
        }
    }
}

void ExpHeap::genInformation_(hostio::Context* context)
{
    Heap::genInformation_(context);
}

void ExpHeap::setFindFreeBlockMode(FindFreeBlockMode mode)
{
    mFindFreeBlockMode = mode;
}

// MemBlockList is sorted by the overlay arena, so make sure the specialization is emitted here as
// well.
template void ListImpl::mergeSortImpl_<MemBlock, int (*)(const MemBlock*, const MemBlock*)>(
    ListNode*, ListNode*, s32, s32, int (*const&)(const MemBlock*, const MemBlock*));
}  // namespace sead
