#pragma once

#include <basis/seadTypes.h>
#include <math/seadVector.h>

namespace uking::act
{

/// Writes the height of the grass at @a pos to @a height and returns whether @a pos is in grass:
/// 0 if there is no grass at @a pos, 1 if there is, and 2 if the grass also satisfies an extra
/// state condition.
s32 getGrassHeightIfPosInGrass(f32* height, const sead::Vector3f& pos);

}  // namespace uking::act
