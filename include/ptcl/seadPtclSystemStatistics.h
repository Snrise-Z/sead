#pragma once

#include <basis/seadTypes.h>
#include <cstddef>

namespace sead
{
namespace ptcl
{
/// A view of the particle system statistics that the SDK keeps for the emitter sets it calculated.
///
/// The counters are members of the opaque nn::vfx::System that PtclSystem derives from, so the
/// leading bytes stand for the remainder of the SDK system and the counters below sit at their
/// real offsets.  xlink2 mirrors this state for its debug output.
///
/// LIBRARY GAP: nn::vfx::System should name these members directly; until it does, the statistics
/// are reached through this view.
struct PtclSystemStatistics
{
    u8 _0[0x1260];  // remainder of the SDK system

    u32 mEmitterSetCount;         // 0x1260
    u32 mEmitterCount;            // 0x1264
    u32 mCalculatedEmitterCount;  // 0x1268
    u32 mParticleCount;           // 0x126c
    u32 mParticleCount0;          // 0x1270
    u32 mParticleCount1;          // 0x1274
    u32 mParticleCount2;          // 0x1278
    u32 mEmitterCountLod0;        // 0x127c
    u32 mEmitterCountLod1;        // 0x1280
    u32 mEmitterCountLod2;        // 0x1284
    u32 mParticleCount3;          // 0x1288
    u32 mParticleCount4;          // 0x128c
};
static_assert(offsetof(PtclSystemStatistics, mEmitterSetCount) == 0x1260,
              "PtclSystemStatistics emitter set count offset mismatch");
static_assert(offsetof(PtclSystemStatistics, mParticleCount4) == 0x128c,
              "PtclSystemStatistics particle count offset mismatch");
}  // namespace ptcl
}  // namespace sead
