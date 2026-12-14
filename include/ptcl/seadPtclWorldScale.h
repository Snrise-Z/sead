#pragma once

#include <basis/seadTypes.h>
#include <cstddef>
#include <prim/seadSafeString.h>

namespace sead
{
namespace ptcl
{
/// Editor description of the particle world scale.
///
/// The class stores the limits of the five world scale parameters that the particle editor
/// exposes together with the preformatted labels the editor shows for them. Every parameter has
/// an enabled label and an "IsEnable=False" variant; update() rebuilds all of them from the
/// current limits.
class PtclWorldScale
{
public:
    PtclWorldScale();
    void update();

private:
    f32 mScaleLimit;   // 0x00 (maximum magnitude of the world scale)
    f32 mRotateLimit;  // 0x04
    f32 mRateLimit;    // 0x08
    f32 mSpeedLimit;   // 0x0c
    s32 mCountLimit;   // 0x10

    FixedSafeString<64> mScaleMinMaxLabel;               // 0x18
    FixedSafeString<64> mScaleMinLabel;                  // 0x70
    FixedSafeString<64> mRateMinMaxLabel;                // 0xc8
    FixedSafeString<64> mRateMinLabel;                   // 0x120
    FixedSafeString<64> mRateTenthMinLabel;              // 0x178
    FixedSafeString<96> mRateMinMenuLabel;               // 0x1d0
    FixedSafeString<96> mRotateMinMaxMenuLabel;          // 0x248
    FixedSafeString<96> mRotateMinMenuLabel;             // 0x2c0
    FixedSafeString<96> mSpeedMinMaxMenuLabel;           // 0x338
    FixedSafeString<96> mSpeedMinMenuLabel;              // 0x3b0
    FixedSafeString<64> mCountMinLabel;                  // 0x428
    FixedSafeString<64> mCountMinOneLabel;               // 0x480
    FixedSafeString<64> mScaleMinMaxDisabledLabel;       // 0x4d8
    FixedSafeString<64> mScaleMinDisabledLabel;          // 0x530
    FixedSafeString<64> mRateMinDisabledLabel;           // 0x588
    FixedSafeString<96> mRotateMinMaxMenuDisabledLabel;  // 0x5e0
    FixedSafeString<96> mRotateMinMenuDisabledLabel;     // 0x658
    FixedSafeString<64> mSpeedMinMaxMenuDisabledLabel;   // 0x6d0
    FixedSafeString<96> mSpeedMinMenuDisabledLabel;      // 0x728
    FixedSafeString<64> mCountMinDisabledLabel;          // 0x7a0
    FixedSafeString<64> mCountMinOneDisabledLabel;       // 0x7f8
    FixedSafeString<64> mCountTenMinLabel;               // 0x850
    FixedSafeString<64> mCountTenMinOneLabel;            // 0x8a8
    FixedSafeString<64> mCountTenMinDisabledLabel;       // 0x900
    FixedSafeString<64> mCountTenMinOneDisabledLabel;    // 0x958
};

static_assert(sizeof(PtclWorldScale) == 0x9b0, "sead::ptcl::PtclWorldScale size mismatch");
}  // namespace ptcl
}  // namespace sead
