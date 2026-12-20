#ifndef SEAD_AUDIO_SOUND_DATA_MGR_CAFE_H_
#define SEAD_AUDIO_SOUND_DATA_MGR_CAFE_H_

#include <basis/seadTypes.h>
#include <prim/seadRuntimeTypeInfo.h>
#include <prim/seadSafeString.h>

#include <nn/atk/SoundDataManager.h>

namespace sead
{
class AudioSoundArchiveBaseCafe;
class AudioSoundHeapCafe;
class Heap;

// Cafe implementation of the sound data manager: an nn::atk::SoundDataManager that owns the
// mounted sound archive and the buffer the SDK builds its file address table in.  It can mount an
// archive from the filesystem or from an image in memory and lets the audio heap load data through
// the SDK sound archive loader of the manager.
class AudioSoundDataMgrCafe : public nn::atk::SoundDataManager
{
public:
    AudioSoundDataMgrCafe();
    virtual ~AudioSoundDataMgrCafe();

    // Attaches the sound heap that data is loaded into to this manager.  The heap has to be told
    // which archive and data manager it belongs to, which happens here.
    void connectSoundHeap(AudioSoundHeapCafe* sound_heap);

    // Sound archive the manager currently has mounted, as the SDK archive it forwards loading to,
    // or null when none is mounted.  The concrete archive is looked up with the sead RTTI.
    nn::atk::SoundArchive* getSoundArchive() const;

    // Overrides the root path that files stored outside of a filesystem archive are resolved
    // against; null keeps the default path.
    void setContentRootPath(const char* content_root_path);

    bool mountSoundArchiveFromFs(const SafeString& path, Heap* heap,
                                 bool is_file_access_thread_safe, bool load_label_string_data);
    bool mountSoundArchiveFromMemory(const void* data, Heap* heap);
    void unmountSoundArchive();

    bool loadData(const char* name, u32 id, u32 offset, AudioSoundHeapCafe* sound_heap);

private:
    // Sets up the SDK file address table of the mounted archive in a new data buffer and registers
    // the archive with the sound driver.
    bool setupManager_(Heap* heap);

    // Whether the sound system is enabled; every operation is a no-op while it is not.
    bool isEnabled_() const;

    AudioSoundArchiveBaseCafe* mSoundArchive;  // 0x240
    u8* mSoundDataMemory;                      // 0x248
    AudioSoundHeapCafe* mSoundHeap;            // 0x250
    const char* mContentRootPath;              // 0x258
    bool mIsAvailable;                         // 0x260
};

static_assert(sizeof(AudioSoundDataMgrCafe) == 0x268, "sead::AudioSoundDataMgrCafe size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_SOUND_DATA_MGR_CAFE_H_
