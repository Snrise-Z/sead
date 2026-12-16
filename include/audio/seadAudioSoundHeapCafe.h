#ifndef SEAD_AUDIO_SOUND_HEAP_CAFE_H_
#define SEAD_AUDIO_SOUND_HEAP_CAFE_H_

#include <basis/seadTypes.h>
#include <hostio/seadHostIONode.h>

#include <nn/atk.h>
#include <nn/atk/SoundDataManager.h>
#include <nn/atk/SoundHeap.h>

namespace sead
{
class Heap;

// Cafe implementation of the sound heap: a nn::atk::SoundHeap whose backing buffer is allocated
// from a sead heap and that can be attached to a sound data manager and sound archive.
class AudioSoundHeapCafe : public nn::atk::SoundHeap, public hostio::Node
{
public:
    AudioSoundHeapCafe(u64 size, Heap* heap);
    ~AudioSoundHeapCafe() override;

    void setSoundDataManagement(nn::atk::SoundDataManager& data_manager,
                                nn::atk::SoundArchive& archive);

private:
    void* mBuffer;                                 // 0x48
    nn::atk::SoundDataManager* mSoundDataManager;  // 0x50
    nn::atk::SoundArchive* mSoundArchive;          // 0x58
};

static_assert(sizeof(AudioSoundHeapCafe) == 0x60, "sead::AudioSoundHeapCafe size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_SOUND_HEAP_CAFE_H_
