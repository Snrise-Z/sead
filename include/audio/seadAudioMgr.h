#ifndef SEAD_AUDIO_MGR_H_
#define SEAD_AUDIO_MGR_H_

#include <audio/seadAudioSubsetBase.h>
#include <basis/seadTypes.h>
#include <container/seadOffsetList.h>
#include <heap/seadDisposer.h>
#include <hostio/seadHostIONode.h>

namespace sead
{
class AudioPlayer;
class AudioResourceLoader;
class AudioResetter;
class AudioSettingParameter;
class AudioSystem;
class Heap;

class AudioMgr : public hostio::Node
{
    SEAD_SINGLETON_DISPOSER(AudioMgr)

public:
    AudioMgr()
        : mAudioSystem(nullptr), mAudioResetter(nullptr), mAudioPlayer(nullptr),
          mResourceLoader(nullptr), mHeap(nullptr), mIsPrepared(false), mIsSystemInitialized(false),
          mIsResetterInitialized(false), mIsPlayerInitialized(false)
    {
        mSubsetList.initOffset(offsetof(AudioSubsetBase, mListNode));
    }

    virtual ~AudioMgr();

    // Kicks off every registered audio subset (AudioMgr::prepare, vtable slot 5).
    void prepare(AudioSettingParameter* param, Heap* heap);
    void calc();
    void exit();

    // Audio system object that AudioMgr owns or that was passed in through the setting
    // parameter; null until AudioMgr::prepare has run.
    AudioSystem* getAudioSystem() const { return mAudioSystem; }

private:
    friend class AudioResetter;
    friend class AudioResetterCafe;

    AudioSystem* mAudioSystem;                // 0x28
    AudioResetter* mAudioResetter;            // 0x30
    AudioPlayer* mAudioPlayer;                // 0x38
    AudioResourceLoader* mResourceLoader;     // 0x40
    OffsetList<AudioSubsetBase> mSubsetList;  // 0x48
    Heap* mHeap;                              // 0x60
    bool mIsPrepared;                         // 0x68
    bool mIsSystemInitialized;                // 0x69
    bool mIsResetterInitialized;              // 0x6a
    bool mIsPlayerInitialized;                // 0x6b
};

static_assert(sizeof(AudioMgr) == 0x70, "sead::AudioMgr size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_MGR_H_
