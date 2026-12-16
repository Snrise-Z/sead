#include <thread/seadAsyncPatternRumbleThread.h>

#include <controller/seadPatternRumbleAddon.h>
#include <time/seadTickSpan.h>
#include <time/seadTickTime.h>

namespace sead
{
AsyncPatternRumbleThread::AsyncPatternRumbleThread(Heap* heap, s32 priority)
    : Thread("AsyncPatternRumbleThread", heap, priority, MessageQueue::BlockType::Blocking,
             0x7fffffff, 0x2000, 1)
{
    mAddonList.initOffset(offsetof(PatternRumbleAddon, mListNode));
    mDuration = static_cast<s64>(static_cast<f32>(TickSpan::cFrequency) * (1.0f / 60.0f));
}

void AsyncPatternRumbleThread::addPatternRumbleAddon(PatternRumbleAddon* addon)
{
    mCriticalSection.lock();
    mAddonList.pushBack(addon);
    mCriticalSection.unlock();
}

void AsyncPatternRumbleThread::removePatternRumbleAddon(PatternRumbleAddon* addon)
{
    mCriticalSection.lock();
    mAddonList.erase(addon);
    mCriticalSection.unlock();
}

// NON_MATCHING: the compiler keeps the thread pointer and the critical section address in
// different callee-saved registers and computes the address of the addon list later than the
// original does; only register allocation and instruction scheduling differ.
void AsyncPatternRumbleThread::calc_(MessageQueue::Element)
{
    TickTime start;
    mCriticalSection.lock();

    while (true)
    {
        bool isPatternEnabled = false;
        for (PatternRumbleAddon& addon : mAddonList)
        {
            addon.calc();
            isPatternEnabled |= addon.isPatternEnable();
        }

        mCriticalSection.unlock();
        if (!isPatternEnabled)
            return;

        TickTime now;
        const TickSpan remaining = mDuration - now.diff(start);
        if (remaining.toS64() > 0)
            sleep(remaining);

        start.setNow();
        mCriticalSection.lock();
    }
}

}  // namespace sead
