#ifndef SEAD_AUDIO_PLAYER_H_
#define SEAD_AUDIO_PLAYER_H_

#include <basis/seadTypes.h>
#include <prim/seadRuntimeTypeInfo.h>

namespace sead
{
class SoundHandle;

// Base class of the sound player objects held by AudioMgr.  The trivial virtual methods have
// empty default implementations; only the methods that AudioMgr dispatches through are declared
// so far.
class AudioPlayer
{
    SEAD_RTTI_BASE(AudioPlayer)

public:
    virtual ~AudioPlayer() = default;

    virtual void initialize() {}
    virtual void finalize() {}
    virtual void calc() {}

    virtual u32 startSound(SoundHandle* handle, u32 soundId) { return 0; }
    virtual u32 startSound(SoundHandle* handle, const char* label) { return 0; }
    virtual u32 holdSound(SoundHandle* handle, u32 soundId) { return 0; }
    virtual u32 holdSound(SoundHandle* handle, const char* label) { return 0; }

    virtual u32 getSoundCount() const { return 0; }
    virtual const char* getSoundName(u32 soundId) const { return nullptr; }
    virtual s32 getSoundId(const char* label) const { return -1; }
};

static_assert(sizeof(AudioPlayer) == 0x8, "sead::AudioPlayer size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_PLAYER_H_
