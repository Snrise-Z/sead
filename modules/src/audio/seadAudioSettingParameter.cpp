#include <audio/seadAudioSettingParameter.h>

#include <audio/seadAudioSubsetBase.h>

namespace sead
{
AudioSettingParameter::AudioSettingParameter()
    : mAudioSystem(nullptr), mAudioResetter(nullptr), mPlayer(nullptr), mResourceLoader(nullptr)
{
    mSubsets.initOffset(offsetof(AudioSubsetBase, mListNode));
}

AudioSettingParameter::~AudioSettingParameter() = default;

void AudioSettingParameter::setAudioSystem(AudioSystem* system)
{
    mAudioSystem = system;
}

void AudioSettingParameter::setPlayer(AudioPlayer* player)
{
    mPlayer = player;
}

void AudioSettingParameter::setResourceLoader(AudioResourceLoader* loader)
{
    mResourceLoader = loader;
}

void AudioSettingParameter::appendSubset(AudioSubsetBase* subset)
{
    mSubsets.pushBack(subset);
}

}  // namespace sead
