#ifndef SEAD_AUDIO_TASK_H_
#define SEAD_AUDIO_TASK_H_

#include <basis/seadTypes.h>
#include <thread/seadAtomic.h>

namespace sead
{
// A unit of work that can be queued on an audio task thread.  The thread keeps the task alive
// with a reference count until it has been processed.
class AudioTask
{
public:
    AudioTask() = default;

    // Entry point of the task, invoked by the audio task thread.
    virtual void taskThreadProc_(bool canceled) = 0;

    void addRef() { mRefCount.fetchAdd(1); }
    void release() { mRefCount.fetchSub(1); }
    s32 getRefCount() const { return mRefCount; }

private:
    Atomic<s32> mRefCount = 0;  // 0x08
};

static_assert(sizeof(AudioTask) == 0x10, "sead::AudioTask size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_TASK_H_
