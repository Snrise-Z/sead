#ifndef SEAD_AUDIO_RESETTER_H_
#define SEAD_AUDIO_RESETTER_H_

#include <basis/seadTypes.h>

namespace sead
{
class AudioMgr;

// Base class of the objects that reset and shut down the audio subsets registered with AudioMgr.
class AudioResetter
{
public:
    AudioResetter();
    virtual ~AudioResetter() = default;

    virtual void initialize(AudioMgr& audioMgr);
    virtual void calc() = 0;

    virtual void reset(int fade_out_frames);
    virtual bool isResetting() const;
    virtual bool isResetDone() const;
    virtual void recoverReset();
    virtual void shutdown(int fade_out_frames);
    virtual bool isShuttingDown() const;
    virtual bool isShutdownDone() const;

protected:
    AudioMgr* mAudioMgr;  // 0x8
};

static_assert(sizeof(AudioResetter) == 0x10, "sead::AudioResetter size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_RESETTER_H_
