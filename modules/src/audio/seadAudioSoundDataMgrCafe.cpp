#include <audio/seadAudioSoundDataMgrCafe.h>

#include <audio/seadAudioFsSoundArchiveCafe.h>
#include <audio/seadAudioMemorySoundArchiveCafe.h>
#include <audio/seadAudioMgr.h>
#include <audio/seadAudioSoundHeapCafe.h>
#include <audio/seadAudioSystemCafe.h>
#include <basis/seadNew.h>
#include <heap/seadHeap.h>

#include <nn/atk/SoundArchive.h>

namespace sead
{
// NON_MATCHING: the loaded nn::atk::SoundDataManager keeps its sound archive loader as a member
// rather than as an extra base, so this class has no secondary base and the original's extra
// store of a secondary vtable pointer is not emitted.  The layout and the base construction are
// otherwise identical.
AudioSoundDataMgrCafe::AudioSoundDataMgrCafe()
    : mSoundArchive(nullptr), mSoundDataMemory(nullptr), mSoundHeap(nullptr),
      mContentRootPath(nullptr), mIsAvailable(false)
{
}

// NON_MATCHING: see the constructor: the secondary vtable pointer of the sound data manager base
// is not re-stored because the loaded nn::atk::SoundDataManager models its loader as a member.
AudioSoundDataMgrCafe::~AudioSoundDataMgrCafe()
{
    if (mIsAvailable)
    {
        nn::atk::SoundDataManager::Finalize();
        mIsAvailable = false;
    }

    if (mSoundArchive)
    {
        delete mSoundArchive;
        mSoundArchive = nullptr;
    }

    if (mSoundDataMemory)
    {
        operator delete[](mSoundDataMemory);
        mSoundDataMemory = nullptr;
    }
}

bool AudioSoundDataMgrCafe::isEnabled_() const
{
    AudioSystemCafe* audio_system =
        DynamicCast<AudioSystemCafe>(AudioMgr::instance()->getAudioSystem());
    return audio_system->isEnabled();
}

void AudioSoundDataMgrCafe::connectSoundHeap(AudioSoundHeapCafe* sound_heap)
{
    if (!isEnabled_())
        return;

    mSoundHeap = sound_heap;
    if (sound_heap == nullptr)
        return;

    nn::atk::SoundArchive* archive = getSoundArchive();
    if (archive == nullptr)
        return;

    mSoundHeap->setSoundDataManagement(*this, *archive);
}

nn::atk::SoundArchive* AudioSoundDataMgrCafe::getSoundArchive() const
{
    if (!isEnabled_())
        return nullptr;

    AudioSoundArchiveBaseCafe* archive = mSoundArchive;
    if (archive == nullptr)
        return nullptr;

    switch (archive->mArchiveType)
    {
    case AudioSoundArchiveBaseCafe::ArchiveType::Fs:
        return DynamicCast<AudioFsSoundArchiveCafe>(archive);
    case AudioSoundArchiveBaseCafe::ArchiveType::Memory:
        return DynamicCast<AudioMemorySoundArchiveCafe>(archive);
    default:
        return nullptr;
    }
}

void AudioSoundDataMgrCafe::setContentRootPath(const char* content_root_path)
{
    mContentRootPath = content_root_path;
}

// NON_MATCHING: the constructor of the archive is inlined and the compiler allocates the
// parameters and schedules the stores to the new archive differently; the same values are written.
bool AudioSoundDataMgrCafe::mountSoundArchiveFromFs(const SafeString& path, Heap* heap,
                                                    bool is_file_access_thread_safe,
                                                    bool load_label_string_data)
{
    if (!isEnabled_())
        return false;

    mSoundArchive = new (heap, 0x1000) AudioFsSoundArchiveCafe(
        heap, mContentRootPath, is_file_access_thread_safe, load_label_string_data);
    mSoundArchive->open(path.cstr());
    return setupManager_(heap);
}

bool AudioSoundDataMgrCafe::setupManager_(Heap* heap)
{
    if (!isEnabled_())
        return false;

    const nn::atk::SoundArchive* archive = getSoundArchive();
    const u32 memory_size =
        static_cast<u32>(nn::atk::SoundDataManager::GetRequiredMemSize(archive));

    mSoundDataMemory = new (heap, 0x1000) u8[memory_size];

    archive = getSoundArchive();
    const bool result =
        nn::atk::SoundDataManager::Initialize(archive, mSoundDataMemory, memory_size);
    mIsAvailable = true;
    return result;
}

bool AudioSoundDataMgrCafe::mountSoundArchiveFromMemory(const void* data, Heap* heap)
{
    if (!isEnabled_())
        return false;

    AudioMemorySoundArchiveCafe* archive = new (heap, 0x1000) AudioMemorySoundArchiveCafe();
    mSoundArchive = archive;
    archive->open(data);
    return setupManager_(heap);
}

void AudioSoundDataMgrCafe::unmountSoundArchive()
{
    if (!isEnabled_())
        return;

    if (mIsAvailable)
    {
        nn::atk::SoundDataManager::Finalize();
        mIsAvailable = false;
    }

    delete mSoundArchive;
    mSoundArchive = nullptr;

    if (mSoundDataMemory)
    {
        operator delete[](mSoundDataMemory);
        mSoundDataMemory = nullptr;
    }
}

bool AudioSoundDataMgrCafe::loadData(const char* name, u32 id, u32 offset,
                                     AudioSoundHeapCafe* sound_heap)
{
    if (!isEnabled_())
        return false;

    if (!isEnabled_())
        return false;

    if (sound_heap == nullptr)
    {
        sound_heap = mSoundHeap;
        if (sound_heap == nullptr)
            return false;
    }

    nn::atk::detail::SoundArchiveLoader& loader = getSoundArchiveLoader();
    if (!loader.IsAvailable())
        return false;

    return loader.LoadData(name, sound_heap, id, offset);
}

}  // namespace sead
