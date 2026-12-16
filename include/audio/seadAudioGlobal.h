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

    // Six aux buses exist; the Cafe sound system renders three of them, so cAuxBus_D, cAuxBus_E and
    // cAuxBus_F are mapped onto cAuxBus_A, cAuxBus_B and cAuxBus_C when effects are attached.
    enum AuxBus
    {
        cAuxBus_A = 0,
        cAuxBus_B = 1,
        cAuxBus_C = 2,
        cAuxBus_D = 3,
        cAuxBus_E = 4,
        cAuxBus_F = 5,
    };
};

}  // namespace sead

#endif  // SEAD_AUDIO_GLOBAL_H_
