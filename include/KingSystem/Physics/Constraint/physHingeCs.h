#pragma once

#include <math/seadVector.h>
#include <prim/seadRuntimeTypeInfo.h>
#include "KingSystem/Physics/Constraint/physConstraint.h"
#include "KingSystem/Utils/Types.h"

class hkpHingeConstraintData;

namespace ksys::phys
{

/// A hinge constraint.
class HingeCs : public Constraint
{
    SEAD_RTTI_OVERRIDE(HingeCs, Constraint)
public:
    /// Set the hinge pivots and twist axes in the local space of the two constrained bodies.
    void setInBodySpace(const sead::Vector3f& pivotA, const sead::Vector3f& pivotB,
                        const sead::Vector3f& axisA, const sead::Vector3f& axisB);

private:
    // The rest of Constraint's layout is not modelled yet, so keep the Havok
    // constraint data pointer at its original offset.
    u8 _58[0x60];                             // 0x58
    hkpHingeConstraintData* mData = nullptr;  // 0xb8
};

KSYS_CHECK_SIZE_NX150(HingeCs, 0xc0);

}  // namespace ksys::phys
