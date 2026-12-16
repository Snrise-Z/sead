#ifndef SEAD_AUDIO_SETTING_PARAMETER_H_
#define SEAD_AUDIO_SETTING_PARAMETER_H_

#include <audio/seadAudioSubsetBase.h>
#include <basis/seadTypes.h>
#include <container/seadOffsetList.h>
#include <framework/seadTaskParameter.h>
#include <prim/seadRuntimeTypeInfo.h>

namespace sead
{
class AudioPlayer;
class AudioResourceLoader;
class AudioResetter;
class AudioSystem;

// Holds the audio objects and subsets that AudioMgr installs when it is prepared.  AudioMgr is
// allowed to read the members directly.
class AudioSettingParameter : public TaskParameter
{
    SEAD_RTTI_OVERRIDE(AudioSettingParameter, TaskParameter)

public:
    AudioSettingParameter();
    virtual ~AudioSettingParameter();

    void setAudioSystem(AudioSystem* system);
    void setPlayer(AudioPlayer* player);
    void setResourceLoader(AudioResourceLoader* loader);
    void appendSubset(AudioSubsetBase* subset);

private:
    friend class AudioMgr;

    AudioSystem* mAudioSystem;             // 0x8
    AudioResetter* mAudioResetter;         // 0x10
    AudioPlayer* mPlayer;                  // 0x18
    AudioResourceLoader* mResourceLoader;  // 0x20
    OffsetList<AudioSubsetBase> mSubsets;  // 0x28
};

static_assert(sizeof(AudioSettingParameter) == 0x40, "sead::AudioSettingParameter size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_SETTING_PARAMETER_H_
