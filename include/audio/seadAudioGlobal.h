#ifndef SEAD_AUDIO_GLOBAL_H_
#define SEAD_AUDIO_GLOBAL_H_

#include <basis/seadTypes.h>

namespace sead
{
// Global audio settings shared by the audio system implementations.  The output modes are not
// numbered like the SDK's own OutputMode enum; the audio system maps them when it applies them.
class AudioGlobal
{
public:
    enum OutputMode
    {
        cOutputMode_Stereo = 0,
        cOutputMode_Mono = 1,
        cOutputMode_Surround = 2,
    };

    enum AuxBus
    {
        cAuxBus_A = 0,
        cAuxBus_B = 1,
        cAuxBus_C = 2,
    };
};

}  // namespace sead

#endif  // SEAD_AUDIO_GLOBAL_H_
