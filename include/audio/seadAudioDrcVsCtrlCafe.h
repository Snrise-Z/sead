#ifndef SEAD_AUDIO_DRC_VS_CTRL_CAFE_H_
#define SEAD_AUDIO_DRC_VS_CTRL_CAFE_H_

#include <audio/seadAudioTask.h>
#include <basis/seadTypes.h>
#include <hostio/seadHostIONode.h>

namespace sead
{
// Cafe implementation of the dynamic range control of the sound system.  The controller is
// driven by an audio task thread, which calls taskThreadProc_ once per audio frame.
class AudioDrcVsCtrlCafe : public hostio::Node, public AudioTask
{
public:
    virtual ~AudioDrcVsCtrlCafe() = default;

    void taskThreadProc_(bool canceled) override;
};

static_assert(sizeof(AudioDrcVsCtrlCafe) == 0x18, "sead::AudioDrcVsCtrlCafe size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_DRC_VS_CTRL_CAFE_H_
