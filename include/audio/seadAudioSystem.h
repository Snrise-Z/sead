#ifndef SEAD_AUDIO_SYSTEM_H_
#define SEAD_AUDIO_SYSTEM_H_

#include <audio/seadAudioGlobal.h>
#include <basis/seadTypes.h>
#include <prim/seadRuntimeTypeInfo.h>

namespace sead
{
// Base class of the audio system objects held by AudioMgr.  Only the virtual methods that
// AudioMgr dispatches through are declared so far.
class AudioSystem
{
    SEAD_RTTI_BASE(AudioSystem)

public:
    virtual ~AudioSystem() = default;

    virtual void initialize() = 0;
    virtual void finalize() = 0;
    // Changes the output mode of the audio hardware.  Returns whether the mode was accepted.
    virtual bool setOutputMode(AudioGlobal::OutputMode) = 0;
};

static_assert(sizeof(AudioSystem) == 0x8, "sead::AudioSystem size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_SYSTEM_H_
