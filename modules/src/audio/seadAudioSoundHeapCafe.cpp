#include <audio/seadAudioSoundHeapCafe.h>

#include <basis/seadNew.h>
#include <heap/seadHeap.h>
#include <heap/seadHeapMgr.h>

namespace sead
{
AudioSoundHeapCafe::AudioSoundHeapCafe(u64 size, Heap* heap)
    : mBuffer(nullptr), mSoundDataManager(nullptr), mSoundArchive(nullptr)
{
    if (heap == nullptr)
        heap = HeapMgr::instance()->getCurrentHeap();

    if (size == 0)
        size = heap->getMaxAllocatableSize(0x1000) - 0x1000;

    mBuffer = new (heap, 0x1000) u8[size];

    nn::atk::SoundHeap::Create(mBuffer, size);
}

AudioSoundHeapCafe::~AudioSoundHeapCafe()
{
    nn::atk::SoundHeap::Destroy();

    if (mBuffer != nullptr)
        operator delete[](mBuffer);
}

void AudioSoundHeapCafe::setSoundDataManagement(nn::atk::SoundDataManager& data_manager,
                                                nn::atk::SoundArchive& archive)
{
    mSoundDataManager = &data_manager;
    mSoundArchive = &archive;
}

}  // namespace sead
