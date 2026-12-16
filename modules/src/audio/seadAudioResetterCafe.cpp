#include <audio/seadAudioResetterCafe.h>

#include <audio/seadAudioMgr.h>
#include <audio/seadAudioPlayerCafe.h>
#include <prim/seadRuntimeTypeInfo.h>

#include <nn/atk/detail/HardwareManager.h>
#include <nn/atk/detail/Util.h>

namespace sead
{
namespace
{
using HardwareManager = nn::atk::detail::driver::HardwareManager;

HardwareManager* getHardwareManager()
{
    return nn::atk::detail::Util::Singleton<HardwareManager>::GetInstance();
}
}  // namespace

AudioResetterCafe::AudioResetterCafe()
    : mResetState(cState_Idle), mShutdownState(cState_Idle), mSavedMasterVolume(1.0f)
{
}

void AudioResetterCafe::initialize(AudioMgr& audioMgr)
{
    AudioResetter::initialize(audioMgr);
}

void AudioResetterCafe::calc()
{
    const f32 volume = getHardwareManager()->GetMasterVolume();

    if (mShutdownState == cState_FadingOut && volume == 0.0f)
    {
        mShutdownState = cState_Done;
    }
    else if (mShutdownState != cState_Done && mResetState == cState_FadingOut && volume == 0.0f)
    {
        AudioPlayerCafe* player = DynamicCast<AudioPlayerCafe>(mAudioMgr->mAudioPlayer);
        player->stopAll(0);
        mResetState = cState_Done;
    }
}

void AudioResetterCafe::reset(int fade_out_frames)
{
    if (mShutdownState != cState_Idle || mResetState != cState_Idle)
        return;

    mSavedMasterVolume = getHardwareManager()->GetMasterVolume();
    getHardwareManager()->SetMasterVolume(0.0f, fade_out_frames);
    AudioResetter::reset(fade_out_frames);
    mResetState = cState_FadingOut;
}

bool AudioResetterCafe::isResetting() const
{
    if (mResetState != cState_Idle)
        return true;

    return AudioResetter::isResetting();
}

bool AudioResetterCafe::isResetDone() const
{
    return AudioResetter::isResetDone() && mResetState == cState_Done;
}

void AudioResetterCafe::recoverReset()
{
    if (mShutdownState != cState_Idle)
        return;

    const f32 volume = mSavedMasterVolume;
    getHardwareManager()->SetMasterVolume(volume, 0);
    AudioResetter::recoverReset();

    AudioPlayerCafe* player = DynamicCast<AudioPlayerCafe>(mAudioMgr->mAudioPlayer);
    player->unpauseAll(0);

    mResetState = cState_Idle;
}

void AudioResetterCafe::shutdown(int fade_out_frames)
{
    if (mShutdownState != cState_Idle)
        return;

    getHardwareManager()->SetMasterVolume(0.0f, fade_out_frames);
    AudioResetter::shutdown(fade_out_frames);
    mShutdownState = cState_FadingOut;
}

bool AudioResetterCafe::isShuttingDown() const
{
    if (mShutdownState != cState_Idle)
        return true;

    return AudioResetter::isShuttingDown();
}

bool AudioResetterCafe::isShutdownDone() const
{
    return AudioResetter::isShutdownDone() && mShutdownState == cState_Done;
}

}  // namespace sead
