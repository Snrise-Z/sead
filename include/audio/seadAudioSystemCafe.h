#ifndef SEAD_AUDIO_SYSTEM_CAFE_H_
#define SEAD_AUDIO_SYSTEM_CAFE_H_

#include <audio/seadAudioSystem.h>
#include <basis/seadTypes.h>

namespace sead
{
// Cafe implementation of the audio system.  Its own members have not been decompiled yet; the
// opaque payload below only exists so that the object has the right size.
class AudioSystemCafe : public AudioSystem
{
    SEAD_RTTI_OVERRIDE(AudioSystemCafe, AudioSystem)

public:
    AudioSystemCafe();

    void initialize() override;
    void finalize() override;
    bool setOutputMode(AudioGlobal::OutputMode) override;

private:
    u8 _8[0x180];
};

static_assert(sizeof(AudioSystemCafe) == 0x188, "sead::AudioSystemCafe size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_SYSTEM_CAFE_H_
