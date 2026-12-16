#pragma once

#include <basis/seadTypes.h>
#include <container/seadOffsetList.h>
#include <thread/seadCriticalSection.h>
#include <thread/seadMessageQueue.h>
#include <thread/seadThread.h>

namespace sead
{
class Heap;
class PatternRumbleAddon;

/// Thread that ticks the rumble patterns of the controller addons registered with it.  The
/// patterns are driven asynchronously so that the game does not have to wait for the rumble
/// data to be sent to the controllers.
class AsyncPatternRumbleThread : public Thread
{
public:
    AsyncPatternRumbleThread(Heap* heap, s32 priority);
    ~AsyncPatternRumbleThread() override = default;

    void addPatternRumbleAddon(PatternRumbleAddon* addon);
    void removePatternRumbleAddon(PatternRumbleAddon* addon);

protected:
    void calc_(MessageQueue::Element msg) override;

private:
    OffsetList<PatternRumbleAddon> mAddonList;  // 0x100
    CriticalSection mCriticalSection;           // 0x118

public:
    // How long calc_ sleeps while patterns are still running, in ticks (see TickSpan).
    s64 mDuration;  // 0x158
};

static_assert(sizeof(AsyncPatternRumbleThread) == 0x160,
              "sead::AsyncPatternRumbleThread size mismatch");

}  // namespace sead
