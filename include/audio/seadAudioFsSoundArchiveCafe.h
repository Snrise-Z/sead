#ifndef SEAD_AUDIO_FS_SOUND_ARCHIVE_CAFE_H_
#define SEAD_AUDIO_FS_SOUND_ARCHIVE_CAFE_H_

#include <audio/seadAudioSoundArchiveBaseCafe.h>
#include <basis/seadTypes.h>
#include <nn/atk/FsSoundArchive.h>

namespace sead
{
class Heap;

// Cafe sound archive that reads its data out of a file on the filesystem.
class AudioFsSoundArchiveCafe : public AudioSoundArchiveBaseCafe, public nn::atk::FsSoundArchive
{
    SEAD_RTTI_OVERRIDE(AudioFsSoundArchiveCafe, AudioSoundArchiveBaseCafe)

public:
    // content_root_path overrides the default root path that external files are resolved
    // against when it is not null.
    AudioFsSoundArchiveCafe(Heap* heap, const char* content_root_path,
                            bool is_file_access_thread_safe, bool load_label_string_data)
        : AudioSoundArchiveBaseCafe(ArchiveType::Fs), mHeap(heap), mHeaderBuffer(nullptr),
          mLabelStringDataBuffer(nullptr), mLoadLabelStringData(load_label_string_data),
          mContentRootPath("/vol/content"), mIsFileAccessThreadSafe(false)
    {
        if (content_root_path)
            mContentRootPath = content_root_path;
        mIsFileAccessThreadSafe = is_file_access_thread_safe;
    }

    ~AudioFsSoundArchiveCafe() override;

    bool open(const void* data) override;
    void close() override;

private:
    Heap* mHeap;  // 0x628
    // Buffers that the archive header and the label string data are loaded into; they are
    // allocated when the archive is opened.
    u8* mHeaderBuffer;           // 0x630
    u8* mLabelStringDataBuffer;  // 0x638
    bool mLoadLabelStringData;   // 0x640
    // Root path that the paths of files stored outside of the archive are resolved against.
    const char* mContentRootPath;  // 0x648
    // Whether the archive's file accesses must be serialised.
    bool mIsFileAccessThreadSafe;  // 0x650
};

static_assert(sizeof(AudioFsSoundArchiveCafe) == 0x658,
              "sead::AudioFsSoundArchiveCafe size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_FS_SOUND_ARCHIVE_CAFE_H_
