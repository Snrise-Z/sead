#include <audio/seadAudioResetter.h>

#include <audio/seadAudioMgr.h>
#include <audio/seadAudioSubsetBase.h>

namespace sead
{
AudioResetter::AudioResetter() : mAudioMgr(nullptr) {}

AudioResetter::~AudioResetter() = default;

void AudioResetter::initialize(AudioMgr& audioMgr)
{
    mAudioMgr = &audioMgr;
}

void AudioResetter::reset(int fade_out_frames)
{
    if (mAudioMgr->mSubsetList.isEmpty())
        return;

    for (auto it = mAudioMgr->mSubsetList.begin(); it != mAudioMgr->mSubsetList.end(); ++it)
        it->reset(fade_out_frames);
}

bool AudioResetter::isResetting() const
{
    if (mAudioMgr->mSubsetList.isEmpty())
        return false;

    for (auto it = mAudioMgr->mSubsetList.begin(); it != mAudioMgr->mSubsetList.end(); ++it)
    {
        if (it->isResetting())
            return true;
    }

    return false;
}

bool AudioResetter::isResetDone() const
{
    if (mAudioMgr->mSubsetList.isEmpty())
        return true;

    for (auto it = mAudioMgr->mSubsetList.begin(); it != mAudioMgr->mSubsetList.end(); ++it)
    {
        if (!it->isResetDone())
            return false;
    }

    return true;
}

void AudioResetter::recoverReset()
{
    if (mAudioMgr->mSubsetList.isEmpty())
        return;

    for (auto it = mAudioMgr->mSubsetList.begin(); it != mAudioMgr->mSubsetList.end(); ++it)
        it->recoverReset();
}

void AudioResetter::shutdown(int fade_out_frames)
{
    if (mAudioMgr->mSubsetList.isEmpty())
        return;

    for (auto it = mAudioMgr->mSubsetList.begin(); it != mAudioMgr->mSubsetList.end(); ++it)
        it->shutdown(fade_out_frames);
}

bool AudioResetter::isShuttingDown() const
{
    if (mAudioMgr->mSubsetList.isEmpty())
        return false;

    for (auto it = mAudioMgr->mSubsetList.begin(); it != mAudioMgr->mSubsetList.end(); ++it)
    {
        if (it->isShuttingDown())
            return true;
    }

    return false;
}

bool AudioResetter::isShutdownDone() const
{
    if (mAudioMgr->mSubsetList.isEmpty())
        return true;

    for (auto it = mAudioMgr->mSubsetList.begin(); it != mAudioMgr->mSubsetList.end(); ++it)
    {
        if (!it->isShutdownDone())
            return false;
    }

    return true;
}

}  // namespace sead
