#pragma once

#include <basis/seadTypes.h>
#include <cstddef>
#include <math/seadVector.h>

namespace sead
{
namespace ptcl
{
/// A particle emitter set.
///
/// Only the members used by the effect system and xlink2 are modelled so far; the rest of the
/// class is kept as opaque storage so that the offsets stay exact.
class EmitterSet
{
public:
    u8 _0[0x2c];          // 0x00
    s32 mEmitterSetId;    // 0x2c
    u8 _30[0x90 - 0x30];  // 0x30
    Vector3f mPosition;   // 0x90
    u8 _9c[0x174 - 0x9c];
    s32 mEmitterCount;  // 0x174 ("E:" in the ELink debug output)
    u8 _178[0x194 - 0x178];
    s32 mParticleCount0;  // 0x194
    s32 mParticleCount1;  // 0x198
    s32 mParticleCount2;  // 0x19c
    u8 _1a0[0x260 - 0x1a0];
};
static_assert(sizeof(EmitterSet) == 0x260, "sead::ptcl::EmitterSet size mismatch");
static_assert(offsetof(EmitterSet, mEmitterSetId) == 0x2c, "EmitterSet id offset mismatch");
static_assert(offsetof(EmitterSet, mPosition) == 0x90, "EmitterSet position offset mismatch");
static_assert(offsetof(EmitterSet, mEmitterCount) == 0x174,
              "EmitterSet emitter count offset mismatch");
static_assert(offsetof(EmitterSet, mParticleCount0) == 0x194,
              "EmitterSet particle counts offset mismatch");
}  // namespace ptcl
}  // namespace sead
