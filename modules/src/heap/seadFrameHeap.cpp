#include <heap/seadFrameHeap.h>

#include <heap/seadHeapMgr.h>
#include <math/seadMathCalcCommon.h>
#include <prim/seadScopedLock.h>
#include <stream/seadStream.h>

#include <atomic>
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

FrameHeap* FrameHeap::create(size_t size, const SafeString& name, Heap* parent, s32 alignment,
                             HeapDirection direction, bool enable_lock)
{
    return tryCreate(size, name, parent, alignment, direction, enable_lock);
}

FrameHeap* FrameHeap::tryCreate(size_t size, const SafeString& name, Heap* parent, s32 alignment,
                                HeapDirection direction, bool enable_lock)
{
    if (parent == nullptr)
    {
        parent = HeapMgr::instance()->getCurrentHeap();
        if (parent == nullptr)
            return nullptr;
    }

    size_t allocated_size;
    if (size != 0)
        allocated_size = size + sizeof(void*) - 1;
    else
        allocated_size = parent->getMaxAllocatableSize(alignment);
    allocated_size &= ~static_cast<size_t>(sizeof(void*) - 1);

    if (allocated_size < sizeof(FrameHeap))
        return nullptr;

    const s32 abs_alignment = Mathi::abs(alignment);
    if ((abs_alignment & (abs_alignment - 1)) != 0)
        return nullptr;

    void* address = parent->tryAlloc(allocated_size, static_cast<s32>(direction) * alignment);
    if (address == nullptr)
        return nullptr;

    const s32 direction_value = static_cast<s32>(direction);
    const s32 heap_direction =
        parent->mDirection == cHeapDirection_Reverse ? -direction_value : direction_value;

    FrameHeap* heap;
    if (heap_direction == static_cast<s32>(cHeapDirection_Forward))
    {
        heap = new (address) FrameHeap(name, parent, address, allocated_size,
                                       static_cast<HeapDirection>(heap_direction), enable_lock);
    }
    else
    {
        void* heap_address = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(address) +
                                                     allocated_size - sizeof(FrameHeap));
        heap =
            new (heap_address) FrameHeap(name, parent, address, allocated_size,
                                         static_cast<HeapDirection>(heap_direction), enable_lock);
    }

    {
        ConditionalScopedLock<CriticalSection> lock(&heap->mCS, heap->isLockEnabled());
        heap->mState.mHeadPtr = heap->getAreaStart_();
        heap->mState.mTailPtr = heap->getAreaEnd_();
    }

    parent->pushBackChild_(heap);
    return heap;
}

void FrameHeap::destroy()
{
    Heap* parent = mParent;
    void* address = mStart;
    this->~FrameHeap();

    if (parent != nullptr && parent->isFreeable())
        parent->free(address);
}

size_t FrameHeap::adjustBack_()
{
    size_t size = reinterpret_cast<uintptr_t>(mState.mHeadPtr) - getStartAddress();
    if (mParent->resizeBack(mStart, size))
    {
        mState.mTailPtr = mState.mHeadPtr;
        mSize = size;
    }
    else
    {
        size = mSize;
    }
    return size;
}

// NON_MATCHING: codegen only: the parent heap pointer and the new resize size are held in
// swapped temporaries; the control flow and arithmetic are identical.
size_t FrameHeap::adjust()
{
    if (mParent == nullptr)
        return mSize;

    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());
    ConditionalScopedLock<CriticalSection> parent_lock(&mParent->mCS, mParent->isLockEnabled());

    if (mDirection == cHeapDirection_Forward)
    {
        if (mState.mTailPtr == reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(mStart) + mSize))
        {
            size_t size = reinterpret_cast<uintptr_t>(mState.mHeadPtr) - getStartAddress();
            if (mParent->resizeBack(mStart, size))
            {
                mState.mTailPtr = mState.mHeadPtr;
                mSize = size;
            }
            else
            {
                size = mSize;
            }
            return size;
        }
    }
    else if (mState.mHeadPtr == getAreaStart_())
    {
        size_t size = getEndAddress() - reinterpret_cast<uintptr_t>(mState.mTailPtr);
        if (mParent->resizeFront(mStart, size))
        {
            mSize = size;
            std::atomic_thread_fence(std::memory_order_seq_cst);
            mState.mHeadPtr = mState.mTailPtr;
            mStart = mState.mTailPtr;
        }
        else
        {
            size = mSize;
        }
        return size;
    }

    return mSize;
}

// NON_MATCHING: codegen only: the direction-times-alignment product is evaluated at 64-bit
// width, the end-of-allocation overflow check is fused into a flag-setting addition, and the
// sign-extension of the reversed alignment is scheduled differently; the logic is identical.
void* FrameHeap::tryAlloc(size_t size, s32 alignment)
{
    HeapMgr* heap_mgr = HeapMgr::instance();

    const size_t min_size = size < sizeof(void*) ? sizeof(void*) : size;
    const size_t aligned_size =
        (min_size + sizeof(void*) - 1) & ~static_cast<size_t>(sizeof(void*) - 1);

    const s32 abs_alignment = Mathi::abs(alignment);
    if ((abs_alignment & (abs_alignment - 1)) != 0)
    {
        invokeAllocFailedCallback(heap_mgr, this, size, alignment, aligned_size, alignment);
        return nullptr;
    }

    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    const s32 direction_alignment = mDirection * alignment;
    if (direction_alignment < 0)
    {
        const s32 reverse_alignment = -direction_alignment;
        const uintptr_t tail = reinterpret_cast<uintptr_t>(mState.mTailPtr);
        const uintptr_t begin = tail - aligned_size;
        if (begin > tail)
        {
            invokeAllocFailedCallback(heap_mgr, this, size, alignment, aligned_size,
                                      reverse_alignment);
            return nullptr;
        }

        const uintptr_t aligned = begin & static_cast<uintptr_t>(direction_alignment);
        if (aligned < reinterpret_cast<uintptr_t>(mState.mHeadPtr))
        {
            invokeAllocFailedCallback(heap_mgr, this, size, alignment, aligned_size,
                                      reverse_alignment);
            return nullptr;
        }

        mState.mTailPtr = reinterpret_cast<void*>(aligned);
        return reinterpret_cast<void*>(aligned);
    }

    const uintptr_t head = reinterpret_cast<uintptr_t>(mState.mHeadPtr);
    const u32 mask = static_cast<u32>(direction_alignment - 1);
    const uintptr_t aligned = (head + mask) & ~static_cast<uintptr_t>(mask);
    const uintptr_t end = aligned + aligned_size;

    if (end < aligned)
    {
        invokeAllocFailedCallback(heap_mgr, this, size, alignment, aligned_size,
                                  direction_alignment);
        return nullptr;
    }

    if (end > reinterpret_cast<uintptr_t>(mState.mTailPtr))
    {
        invokeAllocFailedCallback(heap_mgr, this, size, alignment, aligned_size,
                                  direction_alignment);
        return nullptr;
    }

    mState.mHeadPtr = reinterpret_cast<void*>(end);
    return reinterpret_cast<void*>(aligned);
}

void FrameHeap::free(void*) {}

void* FrameHeap::resizeFront(void*, size_t)
{
    return nullptr;
}

void* FrameHeap::resizeBack(void*, size_t)
{
    return nullptr;
}

void FrameHeap::freeAll()
{
    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    dispose_(nullptr, nullptr);

    mState.mHeadPtr = getAreaStart_();
    mState.mTailPtr = getAreaEnd_();
}

// NON_MATCHING: codegen only: the area end address is formed by adding the start and size with
// the operands in the opposite order; the sum is identical.
void FrameHeap::freeTail()
{
    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    if (mDirection == cHeapDirection_Forward)
    {
        dispose_(mState.mTailPtr, getAreaEnd_());
        mState.mTailPtr = getAreaEnd_();
    }
    else
    {
        dispose_(mStart, mState.mHeadPtr);
        mState.mHeadPtr = getAreaStart_();
    }
}

void FrameHeap::restoreState(const State& state)
{
    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    if (state.mHeadPtr != nullptr && state.mHeadPtr != mState.mHeadPtr &&
        isInclude(state.mHeadPtr) && state.mHeadPtr <= mState.mHeadPtr)
    {
        dispose_(state.mHeadPtr, mState.mHeadPtr);
        mState.mHeadPtr = state.mHeadPtr;
    }

    if (state.mTailPtr != nullptr && state.mTailPtr != mState.mTailPtr &&
        isInclude(state.mTailPtr) && state.mTailPtr >= mState.mTailPtr)
    {
        dispose_(mState.mTailPtr, state.mTailPtr);
        mState.mTailPtr = state.mTailPtr;
    }
}

uintptr_t FrameHeap::getStartAddress() const
{
    return reinterpret_cast<uintptr_t>(mStart);
}

uintptr_t FrameHeap::getEndAddress() const
{
    return reinterpret_cast<uintptr_t>(mStart) + mSize;
}

size_t FrameHeap::getSize() const
{
    return mSize;
}

size_t FrameHeap::getFreeSize() const
{
    ConditionalScopedLock<CriticalSection> lock(const_cast<CriticalSection*>(&mCS),
                                                isLockEnabled());

    return reinterpret_cast<uintptr_t>(mState.mTailPtr) -
           reinterpret_cast<uintptr_t>(mState.mHeadPtr);
}

// NON_MATCHING: codegen only: the bounds check and subtraction are folded into a saturating
// subtraction rather than a separate comparison and select; the result is identical.
size_t FrameHeap::getMaxAllocatableSize(int alignment) const
{
    const s32 abs_alignment = Mathi::abs(alignment);
    if ((abs_alignment & (abs_alignment - 1)) != 0)
        return 0;

    ConditionalScopedLock<CriticalSection> lock(const_cast<CriticalSection*>(&mCS),
                                                isLockEnabled());

    const u32 mask = abs_alignment - 1;
    const uintptr_t head = reinterpret_cast<uintptr_t>(mState.mHeadPtr);
    const uintptr_t begin = (head + mask) & ~static_cast<uintptr_t>(mask);
    const uintptr_t tail = reinterpret_cast<uintptr_t>(mState.mTailPtr);
    size_t free_size = tail - begin;
    if (begin > tail)
        free_size = 0;
    return free_size;
}

// NON_MATCHING: codegen only: the two area endpoint comparisons are scheduled and allocated in
// a different order; the expression is identical.
bool FrameHeap::isInclude(const void* p_void) const
{
    return (p_void < getAreaEnd_()) & (getAreaStart_() <= p_void);
}

bool FrameHeap::isEmpty() const
{
    return mState.mHeadPtr == getAreaStart_() && mState.mTailPtr == getAreaEnd_();
}

bool FrameHeap::isFreeable() const
{
    return false;
}

bool FrameHeap::isResizable() const
{
    return false;
}

bool FrameHeap::isAdjustable() const
{
    return true;
}

void FrameHeap::dump() const
{
    ConditionalScopedLock<CriticalSection> lock(const_cast<CriticalSection*>(&mCS),
                                                isLockEnabled());
}

// NON_MATCHING: codegen only: the default construction of the FixedSafeString<128> used for the
// output differs: the original zero-fills the whole 128-byte string buffer, while the current
// library only writes the terminator byte(s), changing the frame size and register usage.
void FrameHeap::dumpYAML(WriteStream& stream, int i) const
{
    ConditionalScopedLock<CriticalSection> lock(const_cast<CriticalSection*>(&mCS),
                                                isLockEnabled());

    Heap::dumpYAML(stream, i);

    FixedSafeString<128> string;

    if (i > 0)
        string.append(' ', i);
    string.appendWithFormat("  heap_type: FrameHeap\n");
    stream.writeDecorationText(string);
    string.clear();

    if (i > 0)
        string.append(' ', i);
    string.appendWithFormat("  head_ptr: 0x%016llX\n", mState.mHeadPtr);
    stream.writeDecorationText(string);
    string.clear();

    if (i > 0)
        string.append(' ', i);
    string.appendWithFormat("  tail_ptr: 0x%016llX\n", mState.mTailPtr);
    stream.writeDecorationText(string);
}

void FrameHeap::genInformation_(hostio::Context* context)
{
    Heap::genInformation_(context);
}

FrameHeap::FrameHeap(const SafeString& name, Heap* parent, void* address, size_t size,
                     HeapDirection direction, bool enable_lock)
    : Heap(name, parent, address, size, direction, enable_lock), mState()
{
}

FrameHeap::~FrameHeap()
{
    destruct_();
}
}  // namespace sead
