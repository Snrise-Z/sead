#ifndef SEAD_AUDIO_SUBSET_BASE_H_
#define SEAD_AUDIO_SUBSET_BASE_H_

#include <basis/seadTypes.h>
#include <container/seadListImpl.h>
#include <prim/seadRuntimeTypeInfo.h>

namespace sead
{
class AudioMgr;
class Heap;

// Base class of the audio components ("subsets") that AudioMgr keeps and that AudioResetter
// initializes, ticks, resets and shuts down.  The class has no out-of-line functions in the
// binary, so the virtual order below is reconstructed from the vtable slots that AudioMgr and
// AudioResetter dispatch through (initialize at slot 5, calc at slot 7 and the reset/shutdown
// family at slots 10 to 16).
class AudioSubsetBase
{
    SEAD_RTTI_BASE(AudioSubsetBase)

public:
    virtual ~AudioSubsetBase() = default;

    virtual void initialize() = 0;
    virtual void initialize(AudioMgr& audioMgr, Heap* heap) = 0;
    virtual void finalize() = 0;
    virtual void calc() = 0;
    virtual bool isReady() const = 0;
    virtual bool isFinished() const = 0;

    virtual void reset(int) = 0;
    virtual bool isResetting() const = 0;
    virtual bool isResetDone() const = 0;
    virtual void recoverReset() = 0;
    virtual void shutdown(int) = 0;
    virtual bool isShuttingDown() const = 0;
    virtual bool isShutdownDone() const = 0;

protected:
    friend class AudioMgr;
    friend class AudioSettingParameter;

    // List node used by AudioSettingParameter and AudioMgr (list offset 0x8).
    ListNode mListNode;
};

}  // namespace sead

#endif  // SEAD_AUDIO_SUBSET_BASE_H_
