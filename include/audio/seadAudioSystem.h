#ifndef SEAD_AUDIO_SYSTEM_H_
#define SEAD_AUDIO_SYSTEM_H_

#include <audio/seadAudioGlobal.h>
#include <basis/seadTypes.h>
#include <prim/seadRuntimeTypeInfo.h>

namespace sead
{
class AudioFx;
class AudioFxObject;
class ISoundFrameCallback;

// Base class of the audio system objects held by AudioMgr: the seam between the game and the SDK
// sound system (nn::atk on Cafe).  Only the Cafe implementation exists.
class AudioSystem
{
    SEAD_RTTI_BASE(AudioSystem)

public:
    virtual ~AudioSystem() = default;

    virtual void initialize() = 0;
    virtual void finalize() = 0;
    // Changes the output mode of the audio hardware.  Returns whether the mode was accepted.
    virtual bool setOutputMode(AudioGlobal::OutputMode) = 0;
    // Output mode the dynamic range compression has to assume for the current hardware output.
    virtual AudioGlobal::OutputMode getDrcOutputModeInner_() const = 0;

    // Attaches the effect of an FX object to an aux bus.  Returns whether the effect was accepted.
    virtual bool appendEffect(AudioGlobal::AuxBus, AudioFx*) = 0;
    virtual bool appendFxObject(AudioGlobal::AuxBus, AudioFxObject*) = 0;
    // Removes every effect that was appended to the same aux bus.
    virtual void clearEffect(AudioGlobal::AuxBus, int) = 0;
    virtual bool isFinishedClearEffect(AudioGlobal::AuxBus) = 0;

    virtual void appendSoundFrameCallback(ISoundFrameCallback&) = 0;
    virtual void removeSoundFrameCallback(ISoundFrameCallback&) = 0;
    virtual void clearSoundFrameCallback() = 0;

    virtual void initializeSdk_() = 0;
    virtual void finalizeSdk_() = 0;
    virtual void initializeNw_() = 0;
};

static_assert(sizeof(AudioSystem) == 0x8, "sead::AudioSystem size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_SYSTEM_H_
