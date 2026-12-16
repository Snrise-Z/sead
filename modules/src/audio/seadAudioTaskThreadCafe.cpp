#include <audio/seadAudioTaskThreadCafe.h>

namespace sead
{
AudioTaskThreadCafe::AudioTaskThreadCafe(s32 priority, Heap* heap, const SafeString& name,
                                         s32 stack_size, s32 message_queue_size)
    : Thread(name, heap, priority, MessageQueue::BlockType::Blocking, 0x7fffffff, stack_size,
             message_queue_size),
      mTaskProcessor(nullptr)
{
}

AudioTaskThreadCafe::~AudioTaskThreadCafe()
{
    if (!isDone())
        quitAndWaitDoneSingleThread(false);
}

bool AudioTaskThreadCafe::start()
{
    return Thread::start();
}

}  // namespace sead
