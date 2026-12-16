#pragma once

#include <basis/seadTypes.h>
#include <cstddef>
#include <gfx/seadColor.h>
#include <math/seadMatrix.h>
#include <prim/seadSafeString.h>

#include <ptcl/seadPtclWorldScale.h>

namespace sead
{
namespace ptcl
{
/// Editor description of the particle system.
///
/// PtclSystem owns one of these. The game's particle manager registers itself in mManager right
/// after it has constructed the system. The other members hold the values and the labels that the
/// particle editor exposes; nothing in this build reads them, so the members after mWorldScale are
/// named after the values the constructor resets them to.
class PtclEditorInterface
{
public:
    PtclEditorInterface();

private:
    u8 _0[0x8];                            // 0x00
    void* mManager;                        // 0x08
    PtclWorldScale mWorldScale;            // 0x10
    Matrix34f mMatrix;                     // 0x9c0
    Color4f mColor;                        // 0x9f0
    s32 mIndex = 0;                        // 0xa00
    Matrix34f mMatrix2;                    // 0xa04
    f32 mFactor;                           // 0xa34
    FixedSafeString<64> mIndexLabels[16];  // 0xa38 ("[0]" ... "[15]")
    FixedSafeString<64> mNumber1Label;     // 0xfb8 ("数値１")
    FixedSafeString<64> mNumber2Label;     // 0x1010 ("数値２")
};

static_assert(sizeof(PtclEditorInterface) == 0x1068, "PtclEditorInterface size mismatch");
}  // namespace ptcl
}  // namespace sead
