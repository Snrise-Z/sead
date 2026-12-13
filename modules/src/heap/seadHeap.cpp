#include <heap/seadHeap.h>
#include <heap/seadHeapMgr.h>
#include <prim/seadScopedLock.h>

namespace sead
{
Heap::~Heap() = default;

void Heap::appendDisposer_(IDisposer* disposer)
{
    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());
    mDisposerList.pushBack(disposer);
}

void Heap::removeDisposer_(IDisposer* disposer)
{
    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());
    mDisposerList.erase(disposer);
}

Heap* Heap::findContainHeap_(const void* ptr)
{
    if (!isInclude(ptr))
        return nullptr;

    for (auto it = mChildren.begin(); it != mChildren.end(); ++it)
    {
        if (it->isInclude(ptr))
            return it->findContainHeap_(ptr);
    }

    return this;
}

// NON_MATCHING: codegen only: the compiler lays the range-filtered loop out before the unfiltered
// loop, so the entry test branches to one loop instead of falling through to it. The two loop
// bodies contain the same operations.
void Heap::dispose_(const void* begin, const void* end)
{
    mFlag.setBit(Flag::cDisposing);

    for (auto it = mDisposerList.begin(); it != mDisposerList.end();)
    {
        IDisposer* disposer = &*it;

        if (!disposer->mDisposerHeap)
        {
            ++it;
            continue;
        }

        if ((begin || end) && (disposer < begin || end <= disposer))
        {
            ++it;
            continue;
        }

        disposer->~IDisposer();
        it = mDisposerList.begin();
    }

    mFlag.resetBit(Flag::cDisposing);
}

}  // namespace sead
