#include <prim/seadMemUtil.h>

#include <prim/seadScopedLock.h>
#include <thread/seadCriticalSection.h>
#include <thread/seadThread.h>

namespace sead
{
// NON_MATCHING: the compiler short-circuits the stack range test with separate branches and keeps
// the result in an accumulator register instead of combining the two comparisons and returning
// directly, which also changes the instruction count slightly; the logic is identical.
bool MemUtil::isStack(const void* addr)
{
    ThreadMgr* mgr = ThreadMgr::instance();
    if (mgr == nullptr)
        return false;

    if (mgr->mMainThread != nullptr)
    {
        const uintptr_t start = reinterpret_cast<uintptr_t>(mgr->mMainThread->mThreadInner->_stack);
        const uintptr_t end = start + mgr->mMainThread->mStackSize;
        const uintptr_t ptr = reinterpret_cast<uintptr_t>(addr);
        if (start <= ptr && ptr < end)
            return true;
    }

    ScopedLock<CriticalSection> lock(&mgr->mListCS);
    for (Thread* thread : mgr->mList)
    {
        const uintptr_t start = reinterpret_cast<uintptr_t>(thread->mThreadInner->_stack);
        const uintptr_t end = start + thread->mStackSize;
        const uintptr_t ptr = reinterpret_cast<uintptr_t>(addr);
        if (start <= ptr && ptr < end)
            return true;
    }

    return false;
}
}  // namespace sead
