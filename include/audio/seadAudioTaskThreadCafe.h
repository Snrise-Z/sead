#ifndef SEAD_AUDIO_TASK_THREAD_CAFE_H_
#define SEAD_AUDIO_TASK_THREAD_CAFE_H_

#include <basis/seadTypes.h>
#include <thread/seadThread.h>

namespace sead
{
class Heap;

// Cafe implementation of the audio task thread.  It processes the audio tasks that the sound
// system pushes onto its message queue.
class AudioTaskThreadCafe : public Thread
{
public:
    AudioTaskThreadCafe(s32 priority, Heap* heap, const SafeString& name, s32 stack_size,
                        s32 message_queue_size);
    ~AudioTaskThreadCafe() override;

    bool start() override;

protected:
    void calc_(MessageQueue::Element msg) override;

private:
    void* mTaskProcessor;  // 0x100
};

static_assert(sizeof(AudioTaskThreadCafe) == 0x108, "sead::AudioTaskThreadCafe size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_TASK_THREAD_CAFE_H_
