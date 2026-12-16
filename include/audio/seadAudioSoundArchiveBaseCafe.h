#ifndef SEAD_AUDIO_SOUND_ARCHIVE_BASE_CAFE_H_
#define SEAD_AUDIO_SOUND_ARCHIVE_BASE_CAFE_H_

#include <basis/seadTypes.h>
#include <prim/seadRuntimeTypeInfo.h>

namespace sead
{
// Cafe-side base class shared by the filesystem and memory sound archives.  It only adds sead RTTI
// on top of the underlying nn::atk archives so that they can be identified with DynamicCast.
class AudioSoundArchiveBaseCafe
{
    SEAD_RTTI_BASE(AudioSoundArchiveBaseCafe)

public:
    enum class ArchiveType
    {
        Fs = 0,
        Memory = 1,
    };

    explicit AudioSoundArchiveBaseCafe(ArchiveType type) : mArchiveType(type) {}
    virtual ~AudioSoundArchiveBaseCafe() = default;

    virtual bool open(const void* data) = 0;
    virtual void close() = 0;

    ArchiveType mArchiveType;  // 0x8
};

static_assert(sizeof(AudioSoundArchiveBaseCafe) == 0x10,
              "sead::AudioSoundArchiveBaseCafe size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_SOUND_ARCHIVE_BASE_CAFE_H_
