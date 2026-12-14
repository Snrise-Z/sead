#include <audio/seadAudioMgr.h>

#include <audio/seadAudioPlayer.h>
#include <audio/seadAudioPlayerCafe.h>
#include <audio/seadAudioResetter.h>
#include <audio/seadAudioResetterCafe.h>
#include <audio/seadAudioResourceLoader.h>
#include <audio/seadAudioSettingParameter.h>
#include <audio/seadAudioSubsetBase.h>
#include <audio/seadAudioSystem.h>
#include <audio/seadAudioSystemCafe.h>
#include <heap/seadHeapMgr.h>

namespace sead
{
SEAD_SINGLETON_DISPOSER_IMPL(AudioMgr)

void AudioMgr::prepare(AudioSettingParameter* param, Heap* heap)
{
    mHeap = heap ? heap : HeapMgr::instance()->getCurrentHeap();

    if (param)
    {
        mAudioSystem = param->mAudioSystem;
        mAudioResetter = param->mAudioResetter;
        mAudioPlayer = param->mPlayer;
        mResourceLoader = param->mResourceLoader;

        while (!param->mSubsets.isEmpty())
            mSubsetList.pushBack(param->mSubsets.popFront());
    }

    if (!mAudioSystem)
    {
        mAudioSystem = new (heap, 8) AudioSystemCafe();
        mIsSystemInitialized = true;
    }

    if (!mAudioPlayer)
    {
        mAudioPlayer = new (heap, 8) AudioPlayerCafe();
        mIsPlayerInitialized = true;
    }

    if (!mAudioResetter)
    {
        mAudioResetter = new (heap, 8) AudioResetterCafe();
        mIsResetterInitialized = true;
    }

    if (mAudioSystem)
        mAudioSystem->initialize();

    if (mAudioPlayer)
        mAudioPlayer->initialize();

    if (mAudioResetter)
        mAudioResetter->initialize(*this);

    if (mResourceLoader)
        mResourceLoader->initialize(*this);

    if (!mSubsetList.isEmpty())
    {
        for (auto it = mSubsetList.begin(); it != mSubsetList.end(); ++it)
            it->initialize(*this, heap);
    }

    if (mResourceLoader)
        mResourceLoader->load();

    mIsPrepared = true;
}

void AudioMgr::calc()
{
    if (!mIsPrepared)
        return;

    if (mAudioPlayer)
        mAudioPlayer->calc();

    if (mAudioResetter)
        mAudioResetter->calc();

    if (!mSubsetList.isEmpty())
    {
        for (auto it = mSubsetList.begin(); it != mSubsetList.end(); ++it)
            it->calc();
    }
}

void AudioMgr::exit()
{
    if (!mIsPrepared)
        return;

    if (mAudioPlayer)
        mAudioPlayer->finalize();

    if (mResourceLoader)
        mResourceLoader->finalize();

    if (!mSubsetList.isEmpty())
    {
        for (auto it = mSubsetList.begin(); it != mSubsetList.end(); ++it)
            it->finalize();
    }

    if (mAudioSystem)
        mAudioSystem->finalize();

    mIsPrepared = false;
}

AudioMgr::~AudioMgr()
{
    exit();

    if (mIsSystemInitialized)
    {
        if (mAudioSystem)
        {
            delete mAudioSystem;
            mAudioSystem = nullptr;
        }
    }

    if (mIsPlayerInitialized)
    {
        if (mAudioPlayer)
        {
            delete mAudioPlayer;
            mAudioPlayer = nullptr;
        }
    }

    if (mIsResetterInitialized)
    {
        if (mAudioResetter)
        {
            delete mAudioResetter;
            mAudioResetter = nullptr;
        }
    }
}

}  // namespace sead
