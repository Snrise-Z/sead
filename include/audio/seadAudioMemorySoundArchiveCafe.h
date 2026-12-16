#ifndef SEAD_AUDIO_MEMORY_SOUND_ARCHIVE_CAFE_H_
#define SEAD_AUDIO_MEMORY_SOUND_ARCHIVE_CAFE_H_

#include <audio/seadAudioSoundArchiveBaseCafe.h>
#include <basis/seadTypes.h>
#include <nn/atk/MemorySoundArchive.h>

namespace sead
{
// Cafe sound archive that reads its data out of a sound archive image in memory.
class AudioMemorySoundArchiveCafe : public AudioSoundArchiveBaseCafe,
                                    public nn::atk::MemorySoundArchive
{
    SEAD_RTTI_OVERRIDE(AudioMemorySoundArchiveCafe, AudioSoundArchiveBaseCafe)

public:
    AudioMemorySoundArchiveCafe() : AudioSoundArchiveBaseCafe(ArchiveType::Memory) {}

    ~AudioMemorySoundArchiveCafe() override;

    bool open(const void* data) override;
    void close() override;
};

static_assert(sizeof(AudioMemorySoundArchiveCafe) == 0x308,
              "sead::AudioMemorySoundArchiveCafe size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_MEMORY_SOUND_ARCHIVE_CAFE_H_
