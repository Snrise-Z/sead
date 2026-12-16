#include <audio/seadAudioSystemCafe.h>

#include <nn/atk/atk_AuxBus.h>
#include <nn/atk/atk_SoundSystem.h>
#include <nn/atk/detail/HardwareManager.h>
#include <nn/atk/detail/SoundThread.h>
#include <nn/atk/detail/Util.h>

namespace sead
{
namespace
{
// Translates a sead aux bus into the aux bus of the sound system it is rendered on.
nn::atk::AuxBus toAtkAuxBus(AudioGlobal::AuxBus bus)
{
    switch (bus)
    {
    case AudioGlobal::cAuxBus_A:
    case AudioGlobal::cAuxBus_D:
        return nn::atk::AuxBus::AuxBus_A;
    case AudioGlobal::cAuxBus_B:
    case AudioGlobal::cAuxBus_E:
        return nn::atk::AuxBus::AuxBus_B;
    case AudioGlobal::cAuxBus_C:
    case AudioGlobal::cAuxBus_F:
        return nn::atk::AuxBus::AuxBus_C;
    default:
        return nn::atk::AuxBus::AuxBus_A;
    }
}
}  // namespace

AudioSystemCafe::~AudioSystemCafe() = default;

bool AudioSystemCafe::setOutputMode(AudioGlobal::OutputMode mode)
{
    if (!mEnableNw)
        return false;

    nn::atk::OutputMode atk_mode;
    switch (mode)
    {
    case AudioGlobal::cOutputMode_Stereo:
        atk_mode = nn::atk::OutputMode_Stereo;
        break;
    case AudioGlobal::cOutputMode_Mono:
        atk_mode = nn::atk::OutputMode_Mono;
        break;
    case AudioGlobal::cOutputMode_Surround:
        atk_mode = nn::atk::OutputMode_Surround;
        break;
    default:
        return false;
    }

    nn::atk::detail::Util::Singleton<nn::atk::detail::driver::HardwareManager>::GetInstance()
        ->SetOutputMode(atk_mode, nn::atk::OutputDevice_TV);
    return true;
}

AudioGlobal::OutputMode AudioSystemCafe::getDrcOutputModeInner_() const
{
    if (!mEnableNw)
        return static_cast<AudioGlobal::OutputMode>(4);

    const nn::atk::OutputMode atk_mode =
        nn::atk::detail::Util::Singleton<nn::atk::detail::driver::HardwareManager>::GetInstance()
            ->getOutputMode(nn::atk::OutputDevice_TV);

    switch (atk_mode)
    {
    case nn::atk::OutputMode_Mono:
        return AudioGlobal::cOutputMode_Mono;
    case nn::atk::OutputMode_Stereo:
        return AudioGlobal::cOutputMode_Stereo;
    case nn::atk::OutputMode_Surround:
        return AudioGlobal::cOutputMode_Surround;
    default:
        return static_cast<AudioGlobal::OutputMode>(4);
    }
}

void AudioSystemCafe::clearEffect(AudioGlobal::AuxBus bus, int)
{
    if (!mEnableNw)
        return;

    nn::atk::SoundSystem::ClearEffect(toAtkAuxBus(bus), nn::atk::OutputDevice_TV);
}

bool AudioSystemCafe::isFinishedClearEffect(AudioGlobal::AuxBus bus)
{
    if (!mEnableNw)
        return true;

    return nn::atk::SoundSystem::IsClearEffectFinished(toAtkAuxBus(bus), nn::atk::OutputDevice_TV);
}

void AudioSystemCafe::appendSoundFrameCallback(ISoundFrameCallback&)
{
    // The Cafe implementation has nothing to tell the SDK when a callback is appended.
}

void AudioSystemCafe::removeSoundFrameCallback(ISoundFrameCallback& callback)
{
    if (!mEnableNw)
        return;

    mCallbackLock.lock();
    if (mSoundFrameCallbackList.indexOf(&callback) >= 0)
        mSoundFrameCallbackList.erase(&callback);
    mCallbackLock.unlock();

    if (mSoundFrameCallbackList.isEmpty())
        nn::atk::detail::driver::SoundThread::GetInstance()->ClearSoundFrameUserCallback();
}

void AudioSystemCafe::clearSoundFrameCallback()
{
    if (!mEnableNw)
        return;

    mCallbackLock.lock();
    mSoundFrameCallbackList.clear();
    mCallbackLock.unlock();

    nn::atk::detail::driver::SoundThread::GetInstance()->ClearSoundFrameUserCallback();
}

void AudioSystemCafe::setHeap(Heap* heap)
{
    mHeap = heap;
}

void AudioSystemCafe::setCompressor(bool enabled)
{
    mLock.lock();
    mCompressor = enabled;
    mLock.unlock();
}

void AudioSystemCafe::initializeSdk_() {}

void AudioSystemCafe::finalizeSdk_() {}

}  // namespace sead
