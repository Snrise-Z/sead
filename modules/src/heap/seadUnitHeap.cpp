#include <heap/seadHeapMgr.h>
#include <heap/seadUnitHeap.h>
#include <prim/seadSafeString.h>
#include <prim/seadScopedLock.h>
#include <stream/seadStream.h>

#include <new>

namespace sead
{
namespace
{
void initializeFreeList(void* start, s32 unit_size, s32 count)
{
    uintptr_t* ptr = static_cast<uintptr_t*>(start);
    const s32 stride = unit_size / static_cast<s32>(sizeof(uintptr_t));

    for (s32 i = 0; i < count - 1; ++i)
        ptr[i * stride] = reinterpret_cast<uintptr_t>(&ptr[(i + 1) * stride]);
    ptr[(count - 1) * stride] = 0;
}
}  // namespace

UnitHeap* UnitHeap::create(size_t size, const SafeString& name, u32 unit_size, s32 alignment,
                           Heap* parent, bool enable_lock)
{
    return tryCreate(size, name, unit_size, alignment, parent, enable_lock);
}

UnitHeap* UnitHeap::tryCreate(size_t size, const SafeString& name, u32 unit_size, s32 alignment,
                              Heap* parent, bool enable_lock)
{
    if (alignment < 0)
        alignment = -alignment;

    if (unit_size == 0)
        return nullptr;

    if (alignment < static_cast<s32>(sizeof(void*)))
        alignment = sizeof(void*);

    if ((alignment & (alignment - 1)) != 0)
        return nullptr;

    if (parent == nullptr)
    {
        parent = HeapMgr::instance()->getCurrentHeap();
        if (parent == nullptr)
            return nullptr;
    }

    size_t aligned_size;
    if (size != 0)
        aligned_size = (size + sizeof(void*) - 1) & ~(sizeof(void*) - 1);
    else
        aligned_size = parent->getMaxAllocatableSize(alignment) & ~(sizeof(void*) - 1);

    const size_t aligned_unit_size =
        (static_cast<size_t>(alignment - 1) + unit_size) & static_cast<size_t>(-alignment);

    if (aligned_size < aligned_unit_size + sizeof(UnitHeap))
        return nullptr;

    void* address = parent->tryAlloc(aligned_size, sizeof(void*));
    if (address == nullptr)
        return nullptr;

    UnitHeap* heap = new (address) UnitHeap(name, parent, address, aligned_size,
                                            cHeapDirection_Forward, unit_size, enable_lock);
    heap->doCreate(alignment, false, parent);

    return heap;
}

// NON_MATCHING: codegen only: the aligned-address and block-size arithmetic is scheduled and
// register-allocated differently, and mUnitSize is written back at a different point.
void UnitHeap::doCreate(s32 alignment, bool enable_lock, Heap* parent)
{
    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    const u32 alignment_minus_one = alignment - 1;
    const uintptr_t area_address = reinterpret_cast<uintptr_t>(this) + sizeof(UnitHeap);
    uintptr_t area_start =
        (area_address + alignment_minus_one) & ~static_cast<uintptr_t>(alignment_minus_one);

    const u32 unit_size = mUnitSize;
    const bool is_aligned = (area_start == area_address);
    if (is_aligned && enable_lock)
        area_start += alignment;

    const u32 aligned_unit_size = (alignment_minus_one + unit_size) & ~alignment_minus_one;
    mUnitSize = aligned_unit_size;

    mAreaSize = mSize - (area_start - reinterpret_cast<uintptr_t>(this));
    mAreaStart = reinterpret_cast<void*>(area_start);

    const u32 count = mAreaSize / aligned_unit_size;
    mFreeSize = count * aligned_unit_size;
    mFreeList = mAreaStart;

    initializeFreeList(mAreaStart, aligned_unit_size, count);

    mUnitHeapStart = mAreaStart;

    parent->pushBackChild_(this);
}

void UnitHeap::destroy()
{
    Heap* parent = mParent;
    void* address = mStart;
    this->~UnitHeap();

    if (parent != nullptr && parent->isFreeable())
        parent->free(address);
}

// NON_MATCHING: codegen only: the free-list setup is scheduled and register-allocated differently.
void UnitHeap::freeAll()
{
    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    dispose_(nullptr, nullptr);

    const u32 unit_size = mUnitSize;
    const u32 count = mAreaSize / unit_size;
    mFreeSize = count * unit_size;
    mFreeList = mAreaStart;

    initializeFreeList(mAreaStart, unit_size, count);

    mUnitHeapStart = mAreaStart;
}

// NON_MATCHING: codegen only: the heap pointer and the lock pointer are held in different
// registers.
void* UnitHeap::tryAlloc(size_t size, s32 alignment)
{
    if (alignment < 0 || size > mUnitSize || (mUnitSize & (alignment - 1)) != 0)
    {
        if (HeapMgr* heap_mgr = HeapMgr::instance())
        {
            if (HeapMgr::IAllocFailedCallback* callback = heap_mgr->getAllocFailedCallback())
            {
                HeapMgr::AllocFailedCallbackArg arg;
                arg.heap = this;
                arg.request_size = size;
                arg.request_alignment = alignment;
                arg.alloc_size = size;
                arg.alloc_alignment = alignment;
                callback->invoke(&arg);
            }
        }
        return nullptr;
    }

    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    void* ptr = mFreeList;
    if (ptr == nullptr)
    {
        if (HeapMgr* heap_mgr = HeapMgr::instance())
        {
            if (HeapMgr::IAllocFailedCallback* callback = heap_mgr->getAllocFailedCallback())
            {
                HeapMgr::AllocFailedCallbackArg arg;
                arg.heap = this;
                arg.request_size = size;
                arg.request_alignment = alignment;
                arg.alloc_size = mUnitSize;
                arg.alloc_alignment = alignment;
                callback->invoke(&arg);
            }
        }
        return nullptr;
    }

    mFreeList = *static_cast<void**>(ptr);
    mFreeSize -= mUnitSize;
    return ptr;
}

// NON_MATCHING: codegen only: the heap pointer and the block pointer are held in the opposite
// registers.
void UnitHeap::free(void* ptr)
{
    if (ptr == nullptr)
        return;

    if (!isInclude(ptr))
        return;

    if (mFlag.isOnBit(Flag::cDisposing))
        return;

    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    *static_cast<void**>(ptr) = mFreeList;
    mFreeSize += mUnitSize;
    mFreeList = ptr;
}

void* UnitHeap::resizeFront(void*, size_t)
{
    return nullptr;
}

void* UnitHeap::resizeBack(void*, size_t)
{
    return nullptr;
}

uintptr_t UnitHeap::getStartAddress() const
{
    return reinterpret_cast<uintptr_t>(mStart);
}

uintptr_t UnitHeap::getEndAddress() const
{
    return reinterpret_cast<uintptr_t>(mStart) + mSize;
}

size_t UnitHeap::getSize() const
{
    return mSize;
}

size_t UnitHeap::getFreeSize() const
{
    return mFreeSize;
}

size_t UnitHeap::getMaxAllocatableSize(int) const
{
    return mFreeList != nullptr ? mUnitSize : 0;
}

bool UnitHeap::isInclude(const void* p_void) const
{
    return (p_void < static_cast<const u8*>(mAreaStart) + mAreaSize) & (mAreaStart <= p_void);
}

bool UnitHeap::isEmpty() const
{
    return mFreeSize == static_cast<u32>(mAreaSize / mUnitSize) * mUnitSize;
}

bool UnitHeap::isFreeable() const
{
    return true;
}

bool UnitHeap::isResizable() const
{
    return false;
}

bool UnitHeap::isAdjustable() const
{
    return false;
}

size_t UnitHeap::adjust()
{
    return mSize;
}

void UnitHeap::dump() const
{
    ConditionalScopedLock<CriticalSection> lock(const_cast<CriticalSection*>(&mCS),
                                                isLockEnabled());
}

// NON_MATCHING: codegen only: the default construction of the FixedSafeString<128> used for the
// output differs: the original zero-fills the whole 128-byte string buffer, while the current
// library only writes the terminator byte(s), changing the frame size and register usage.
void UnitHeap::dumpYAML(WriteStream& stream, int i) const
{
    ConditionalScopedLock<CriticalSection> lock(const_cast<CriticalSection*>(&mCS),
                                                isLockEnabled());

    Heap::dumpYAML(stream, i);

    FixedSafeString<128> string;
    string.append(' ', i);
    string.appendWithFormat("  heap_type: UnitHeap\n");
    stream.writeDecorationText(string);

    string.clear();
    string.append(' ', i);
    string.appendWithFormat("  block_size: %llu\n", mUnitSize);
    stream.writeDecorationText(string);

    string.clear();
    string.append(' ', i);
    string.appendWithFormat("  area_start: %llu\n", mAreaStart);
    stream.writeDecorationText(string);

    string.clear();
    string.append(' ', i);
    string.appendWithFormat("  area_size: %llu\n", mAreaSize);
    stream.writeDecorationText(string);
}

void UnitHeap::genInformation_(hostio::Context* context)
{
    Heap::genInformation_(context);
}

UnitHeap::UnitHeap(const SafeString& name, Heap* parent, void* address, size_t size,
                   HeapDirection direction, u32 unit_size, bool enable_lock)
    : Heap(name, parent, address, size, direction, enable_lock), mUnitSize(unit_size),
      mAreaStart(nullptr), mAreaSize(0), mFreeSize(0), mFreeList(nullptr), mUnitHeapStart(nullptr)
{
}

UnitHeap::~UnitHeap()
{
    destruct_();
}
}  // namespace sead
