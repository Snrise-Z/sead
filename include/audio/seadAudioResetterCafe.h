#ifndef SEAD_AUDIO_RESETTER_CAFE_H_
#define SEAD_AUDIO_RESETTER_CAFE_H_

#include <audio/seadAudioResetter.h>
#include <basis/seadTypes.h>

namespace sead
{
// Cafe implementation of the audio resetter.  It lowers the master volume before resetting or
// shutting down the subsets and remembers the volume while the reset is in progress so that it can
// be restored afterwards.
class AudioResetterCafe : public AudioResetter
{
public:
    AudioResetterCafe();

    void initialize(AudioMgr& audioMgr) override;
    void calc() override;

    void reset(int fade_out_frames) override;
    bool isResetting() const override;
    bool isResetDone() const override;
    void recoverReset() override;
    void shutdown(int fade_out_frames) override;
    bool isShuttingDown() const override;
    bool isShutdownDone() const override;

private:
    enum State
    {
        cState_Idle = 0,
        /// The fade-out is running.
        cState_FadingOut = 1,
        /// The fade-out finished and the subsets have been reset/shut down.
        cState_Done = 2,
    };

    State mResetState;       // 0x10
    State mShutdownState;    // 0x14
    f32 mSavedMasterVolume;  // 0x18
};

static_assert(sizeof(AudioResetterCafe) == 0x20, "sead::AudioResetterCafe size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_RESETTER_CAFE_H_
