#ifndef SEAD_AUDIO_PLAYER_CAFE_H_
#define SEAD_AUDIO_PLAYER_CAFE_H_

#include <audio/seadAudioPlayer.h>
#include <basis/seadTypes.h>

namespace sead
{
// Cafe implementation of the sound player.  Its own members have not been decompiled yet; the
// opaque payload below only exists so that the object has the right size.
class AudioPlayerCafe : public AudioPlayer
{
    SEAD_RTTI_OVERRIDE(AudioPlayerCafe, AudioPlayer)

public:
    AudioPlayerCafe();

    void initialize() override;
    void finalize() override;
    void calc() override;

    /// Stops every sound that is currently playing, fading out over the given number of frames.
    void stopAll(int fade_frame);
    /// Resumes every sound that was stopped by stopAll, fading in over the given number of frames.
    void unpauseAll(int fade_frame);

private:
    u8 _8[0x3c0];
};

static_assert(sizeof(AudioPlayerCafe) == 0x3c8, "sead::AudioPlayerCafe size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_PLAYER_CAFE_H_
