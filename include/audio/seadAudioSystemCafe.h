#ifndef SEAD_AUDIO_SYSTEM_CAFE_H_
#define SEAD_AUDIO_SYSTEM_CAFE_H_

#include <audio/seadAudioSystem.h>
#include <basis/seadTypes.h>
#include <container/seadOffsetList.h>
#include <hostio/seadHostIONode.h>
#include <thread/seadCriticalSection.h>

namespace sead
{
class AudioFx;
class AudioFxObject;
class AudioTaskThreadCafe;
class Heap;
class ISoundFrameCallback;

// Cafe implementation of the audio system.  It owns the SDK sound system (nn::atk) whose work
// memory is allocated from a sead heap, the audio task thread and the list of sound frame
// callbacks.
class AudioSystemCafe : public AudioSystem, public hostio::Node
{
    SEAD_RTTI_OVERRIDE(AudioSystemCafe, AudioSystem)

public:
    ~AudioSystemCafe() override;
    AudioSystemCafe();

    void initialize() override;
    void finalize() override;
    bool setOutputMode(AudioGlobal::OutputMode mode) override;
    AudioGlobal::OutputMode getDrcOutputModeInner_() const override;
    bool appendEffect(AudioGlobal::AuxBus bus, AudioFx* fx) override;
    bool appendFxObject(AudioGlobal::AuxBus bus, AudioFxObject* fx_object) override;
    void clearEffect(AudioGlobal::AuxBus bus, int) override;
    bool isFinishedClearEffect(AudioGlobal::AuxBus bus) override;
    void appendSoundFrameCallback(ISoundFrameCallback& callback) override;
    void removeSoundFrameCallback(ISoundFrameCallback& callback) override;
    void clearSoundFrameCallback() override;
    void initializeSdk_() override;
    void finalizeSdk_() override;
    void initializeNw_() override;

    void setHeap(Heap* heap);
    void setCompressor(bool enabled);

    // Whether the SDK sound system is enabled and advanced methods have an effect.
    bool isEnabled() const { return mEnableNw; }

private:
    // Work memory and parameters of the SDK sound system.  The two pointers are shared with the
    // audio task thread, which is why they are guarded by mLock.

    void* mSoundSystemMemory;    // 0x10
    u64 mSoundSystemMemorySize;  // 0x18

    // 0x20: nn::atk::SoundSystem::SoundSystemParam, whose declaration is still missing.
    u8 _20[0x70];

    s32 _90;                // 0x90
    s32 _94;                // 0x94
    s32 _98;                // 0x98
    bool mCompressor;       // 0x9c
    CriticalSection mLock;  // 0xa0

    // When set, finalize() only releases the work memory and the task thread and leaves the sound
    // system itself running.  It is true from construction on.
    bool mIsSoundSystemStopped;  // 0xe0

    Heap* mHeap;                                              // 0xe8
    u8* mSoundSystemMemoryBuffer;                             // 0xf0
    bool mInitialized;                                        // 0xf8
    OffsetList<ISoundFrameCallback> mSoundFrameCallbackList;  // 0x100
    CriticalSection mCallbackLock;                            // 0x118
    AudioTaskThreadCafe* mTaskThread;                         // 0x158
    // Whether initialize() creates the audio task thread.
    bool mCreateTaskThread;   // 0x160
    s32 mTaskThreadPriority;  // 0x164

    // 0x168: sead::AudioDrcVsCtrlCafe, which has not been decompiled yet.
    u8 _168[0x18];
    bool mEnableNw;  // 0x180
};

static_assert(sizeof(AudioSystemCafe) == 0x188, "sead::AudioSystemCafe size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_SYSTEM_CAFE_H_
