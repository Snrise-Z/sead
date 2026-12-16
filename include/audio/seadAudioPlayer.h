#ifndef SEAD_AUDIO_PLAYER_H_
#define SEAD_AUDIO_PLAYER_H_

#include <basis/seadTypes.h>
#include <prim/seadRuntimeTypeInfo.h>

namespace sead
{
class SoundHandle;

// Base class of the sound player objects held by AudioMgr.  The default implementations do
// nothing; only the methods that AudioMgr and the game dispatch through are declared so far.
class AudioPlayer
{
    SEAD_RTTI_BASE(AudioPlayer)

public:
    virtual ~AudioPlayer();

    virtual void initialize();
    virtual void finalize();
    virtual void calc();

    virtual u32 startSound(SoundHandle* handle, u32 soundId);
    virtual u32 startSound(SoundHandle* handle, const char* label);
    virtual u32 holdSound(SoundHandle* handle, u32 soundId);
    virtual u32 holdSound(SoundHandle* handle, const char* label);

    virtual u32 getSoundCount() const;
    virtual const char* getSoundName(u32 soundId) const;
    virtual s32 getSoundId(const char* label) const;
};

static_assert(sizeof(AudioPlayer) == 0x8, "sead::AudioPlayer size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_PLAYER_H_
