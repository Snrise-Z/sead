#ifndef SEAD_AUDIO_RESETTER_CAFE_H_
#define SEAD_AUDIO_RESETTER_CAFE_H_

#include <audio/seadAudioResetter.h>
#include <basis/seadTypes.h>

namespace sead
{
// Cafe implementation of the audio resetter.
class AudioResetterCafe : public AudioResetter
{
public:
    AudioResetterCafe();

    void initialize(AudioMgr& audioMgr) override;
    void calc() override;

private:
    u64 _10;  // 0x10
    f32 _18;  // 0x18
};

static_assert(sizeof(AudioResetterCafe) == 0x20, "sead::AudioResetterCafe size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_RESETTER_CAFE_H_
