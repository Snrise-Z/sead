#include <heap/seadSeparateHeap.h>

#include <heap/seadHeapMgr.h>
#include <prim/seadScopedLock.h>
#include <stream/seadStream.h>

#include <new>

namespace sead
{
namespace
{
void invokeAllocFailedCallback(HeapMgr* heap_mgr, Heap* heap, size_t size, s32 alignment,
                               size_t alloc_size, s32 alloc_alignment)
{
    if (heap_mgr == nullptr)
        return;

    HeapMgr::IAllocFailedCallback* callback = heap_mgr->getAllocFailedCallback();
    if (callback == nullptr)
        return;

    HeapMgr::AllocFailedCallbackArg arg;
    arg.heap = heap;
    arg.request_size = size;
    arg.request_alignment = alignment;
    arg.alloc_size = alloc_size;
    arg.alloc_alignment = alloc_alignment;
    callback->invoke(&arg);
}
}  // namespace

u64 SeparateHeap::getManagementAreaSize(u64 numBlocks)
{
    return sizeof(SeparateHeap) + numBlocks * sizeof(Block);
}

// NON_MATCHING: codegen only: the free-block pool is linked with a different unroll factor and
// the descriptor initialization is scheduled differently.
SeparateHeap* SeparateHeap::create(const SafeString& name, void* buffer, u64 areaSize,
                                   void* address, u64 size, bool enableWarning)
{
    return new (buffer)
        SeparateHeap(name, nullptr, address, size, cHeapDirection_Forward, enableWarning, areaSize);
}

SeparateHeap::SeparateHeap(const SafeString& name, Heap* parent, void* address, size_t size,
                           HeapDirection direction, bool enableWarning, u64 areaSize)
    : Heap(name, parent, address, size, direction, enableWarning), mFreeBlockPool(nullptr),
      mBlockArray(nullptr), mBlockCount(0)
{
    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    Block* blocks =
        reinterpret_cast<Block*>(reinterpret_cast<uintptr_t>(this) + sizeof(SeparateHeap));
    if (blocks == nullptr)
        return;

    const u32 numBlocks = static_cast<u32>((areaSize - sizeof(SeparateHeap)) / sizeof(Block));
    if (numBlocks == 0)
        return;

    mFreeBlockPool = blocks;
    for (u32 i = 0; i < numBlocks - 1; ++i)
        blocks[i].mNext = &blocks[i + 1];
    blocks[numBlocks - 1].mNext = nullptr;
    mBlockArray = blocks;
    mBlockCount = numBlocks;
}

SeparateHeap::~SeparateHeap()
{
    destruct_();
}

void SeparateHeap::destroy()
{
    Heap* parent = mParent;
    this->~SeparateHeap();

    if (parent != nullptr && parent->isFreeable())
        parent->free(this);
}

size_t SeparateHeap::adjust()
{
    return getSize();
}

// NON_MATCHING: codegen only: the allocation-failure paths are merged, a few redundant
// descriptor resets are eliminated and the region search is scheduled differently.
void* SeparateHeap::tryAlloc(size_t size, s32 alignment)
{
    HeapMgr* heap_mgr = HeapMgr::instance();

    const s32 abs_alignment = alignment < 0 ? -alignment : alignment;
    const size_t alloc_size = size < sizeof(void*) ? sizeof(void*) : size;

    if ((abs_alignment & (abs_alignment - 1)) != 0)
    {
        invokeAllocFailedCallback(heap_mgr, this, size, alignment, alloc_size, abs_alignment);
        return nullptr;
    }

    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    if (mBlockList.size() >= static_cast<s32>(mBlockCount))
    {
        invokeAllocFailedCallback(heap_mgr, this, size, alignment, alloc_size, abs_alignment);
        return nullptr;
    }

    const uintptr_t mask = static_cast<uintptr_t>(abs_alignment) - 1;
    uintptr_t cursor = reinterpret_cast<uintptr_t>(mStart);
    uintptr_t address = 0;
    Block* found = nullptr;

    for (Block& block : mBlockList)
    {
        const uintptr_t aligned = (cursor + mask) & ~mask;
        const s64 gap = static_cast<s64>(reinterpret_cast<uintptr_t>(block.mAddress)) -
                        static_cast<s64>(aligned);
        if (gap >= static_cast<s64>(alloc_size))
        {
            address = aligned;
            found = &block;
            break;
        }

        cursor = reinterpret_cast<uintptr_t>(block.mAddress) + block.mSize;
    }

    if (found == nullptr)
    {
        const uintptr_t aligned = (cursor + mask) & ~mask;
        const uintptr_t end = reinterpret_cast<uintptr_t>(mStart) + mSize;
        if (static_cast<s64>(end) - static_cast<s64>(aligned) < static_cast<s64>(alloc_size))
        {
            invokeAllocFailedCallback(heap_mgr, this, size, alignment, alloc_size, abs_alignment);
            return nullptr;
        }
        address = aligned;
    }

    Block* block = mFreeBlockPool;
    mFreeBlockPool = block->mNext;
    block->mAddress = reinterpret_cast<void*>(address);
    block->mSize = alloc_size;
    if (found != nullptr)
        mBlockList.insertBefore(found, block);
    else
        mBlockList.pushBack(block);

    return reinterpret_cast<void*>(address);
}

// NON_MATCHING: codegen only: the block-list walk tracks the list node instead of the block
// pointer and folds the node-to-block conversion into a pre-indexed load.
void SeparateHeap::free(void* ptr)
{
    if (ptr == nullptr)
        return;

    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    for (Block& block : mBlockList)
    {
        if (block.mAddress == ptr)
        {
            mBlockList.erase(&block);
            block.mNext = mFreeBlockPool;
            mFreeBlockPool = &block;
            break;
        }
    }
}

// NON_MATCHING: codegen only: the list walk goes through the BlockList front/next helpers and the
// descriptor fields are loaded with a folded address.
void* SeparateHeap::resizeFront(void* p_void, size_t size)
{
    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    for (Block* block = mBlockList.front(); block != nullptr; block = mBlockList.next(block))
    {
        if (block->mAddress != p_void)
            continue;

        if (block->mSize >= size)
        {
            if (block->mSize == size)
                return p_void;

            block->mAddress = static_cast<u8*>(p_void) + (block->mSize - size);
            block->mSize = size;
            return block->mAddress;
        }

        uintptr_t boundary;
        Block* prev = mBlockList.prev(block);
        if (prev != nullptr)
            boundary = reinterpret_cast<uintptr_t>(prev->mAddress) + prev->mSize;
        else
            boundary = reinterpret_cast<uintptr_t>(mStart);

        const uintptr_t new_address = reinterpret_cast<uintptr_t>(p_void) - (size - block->mSize);
        if (new_address < boundary)
            return nullptr;

        block->mAddress = reinterpret_cast<void*>(new_address);
        block->mSize = size;
        return block->mAddress;
    }

    return nullptr;
}

// NON_MATCHING: codegen only: the list walk goes through the BlockList front/next helpers and the
// descriptor fields are loaded with a folded address.
void* SeparateHeap::resizeBack(void* p_void, size_t size)
{
    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    for (Block* block = mBlockList.front(); block != nullptr; block = mBlockList.next(block))
    {
        if (block->mAddress != p_void)
            continue;

        if (block->mSize >= size)
        {
            if (block->mSize != size)
                block->mSize = size;
            return p_void;
        }

        uintptr_t boundary;
        Block* next = mBlockList.next(block);
        if (next != nullptr)
            boundary = reinterpret_cast<uintptr_t>(next->mAddress);
        else
            boundary = reinterpret_cast<uintptr_t>(mStart) + mSize;

        if (reinterpret_cast<uintptr_t>(p_void) + size > boundary)
            return nullptr;

        block->mSize = size;
        return p_void;
    }

    return nullptr;
}

// NON_MATCHING: codegen only: the block-list drain is scheduled and register-allocated
// differently.
void SeparateHeap::freeAll()
{
    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    dispose_(nullptr, nullptr);

    for (auto it = mBlockList.begin(); it != mBlockList.end();)
    {
        Block& block = *it;
        ++it;
        mBlockList.erase(&block);
        block.mNext = mFreeBlockPool;
        mFreeBlockPool = &block;
    }
}

uintptr_t SeparateHeap::getStartAddress() const
{
    return reinterpret_cast<uintptr_t>(mStart);
}

uintptr_t SeparateHeap::getEndAddress() const
{
    return reinterpret_cast<uintptr_t>(mStart) + getSize();
}

size_t SeparateHeap::getSize() const
{
    return mSize;
}

// NON_MATCHING: codegen only: the block list is walked through the BlockList front/next helpers,
// so the loop is count-guarded and terminated with a null check instead of walking the list nodes
// against the sentinel.
size_t SeparateHeap::getFreeSize() const
{
    size_t used = 0;
    Block* block = mBlockList.front();
    while (block != nullptr)
    {
        used += block->mSize;
        block = mBlockList.next(block);
    }

    return mSize - used;
}

// NON_MATCHING: codegen only: the block address/size pair is loaded with a pre-indexed pair load
// and the tail gap is computed with a saturating subtraction.
size_t SeparateHeap::getMaxAllocatableSize(int alignment) const
{
    const uintptr_t mask = static_cast<uintptr_t>(static_cast<u32>(alignment - 1));
    uintptr_t cursor = reinterpret_cast<uintptr_t>(mStart);
    size_t max_size = 0;

    for (ListNode* node = mBlockList.firstNode(); node != mBlockList.endNode(); node = node->next())
    {
        Block* block = BlockList::toBlock(node);
        const uintptr_t aligned = (cursor + mask) & ~mask;
        const uintptr_t block_address = reinterpret_cast<uintptr_t>(block->mAddress);
        if (aligned < block_address)
        {
            const size_t gap = block_address - aligned;
            if (gap > max_size)
                max_size = gap;
        }
        cursor = block_address + block->mSize;
    }

    const uintptr_t aligned = (cursor + mask) & ~mask;
    const uintptr_t end = reinterpret_cast<uintptr_t>(mStart) + mSize;
    if (aligned < end)
    {
        const size_t gap = end - aligned;
        if (gap > max_size)
            max_size = gap;
    }

    return max_size;
}

// NON_MATCHING: codegen only: the operands of the region-end address sum are swapped.
bool SeparateHeap::isInclude(const void* p_void) const
{
    return mStart <= p_void && p_void < static_cast<const u8*>(mStart) + mSize;
}

bool SeparateHeap::isEmpty() const
{
    return mBlockList.size() == 0;
}

bool SeparateHeap::isFreeable() const
{
    return true;
}

bool SeparateHeap::isResizable() const
{
    return true;
}

bool SeparateHeap::isAdjustable() const
{
    return false;
}

// NON_MATCHING: codegen only: the block-list walk folds the node-to-block conversion into the
// node addressing instead of materializing the block pointer.
void SeparateHeap::dump() const
{
    ConditionalScopedLock<CriticalSection> lock(const_cast<CriticalSection*>(&mCS),
                                                isLockEnabled());
    // The block list is walked while the heap lock is held; the listing itself is omitted in
    // release builds.
    ConditionalScopedLock<CriticalSection> block_lock(const_cast<CriticalSection*>(&mCS),
                                                      isLockEnabled());
    for (Block& block : mBlockList)
    {
        (void)block;
    }
}

// NON_MATCHING: codegen only: the default construction of the FixedSafeString<128> used for the
// output differs: the original zero-fills the whole 128-byte string buffer, while the current
// library only writes the terminator byte(s), changing the frame size and register usage.
void SeparateHeap::dumpYAML(WriteStream& stream, int i) const
{
    ConditionalScopedLock<CriticalSection> lock(const_cast<CriticalSection*>(&mCS),
                                                isLockEnabled());

    Heap::dumpYAML(stream, i);

    FixedSafeString<128> string;
    if (i > 0)
        string.append(' ', i);
    string.appendWithFormat("  heap_type: SeparateHeap\n");
    stream.writeDecorationText(string);
    string.clear();

    if (i > 0)
        string.append(' ', i);
    string.appendWithFormat("  block_list_size: %d\n", mBlockList.size());
    stream.writeDecorationText(string);
}

void SeparateHeap::genInformation_(hostio::Context* context)
{
    Heap::genInformation_(context);
}
}  // namespace sead
