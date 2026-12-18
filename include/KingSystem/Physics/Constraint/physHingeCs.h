#pragma once

#include <math/seadVector.h>
#include <prim/seadRuntimeTypeInfo.h>
#include "KingSystem/Physics/Constraint/physConstraint.h"
#include "KingSystem/Utils/Types.h"

class hkpHingeConstraintData;

namespace sead
{
class Heap;
}

namespace ksys::phys
{

/// A hinge constraint.
class HingeCs : public Constraint
{
    SEAD_RTTI_OVERRIDE(HingeCs, Constraint)
public:
    /// Parameters used to create a hinge constraint.
    struct Param
    {
        /// The two bodies that the hinge connects.
        RigidBody* mBodyA = nullptr;  // 0x00
        /// Second body; also the fallback body when no static compound body is given.
        RigidBody* mBodyB = nullptr;  // 0x08
        /// Static compound rigid body group, or null to use mBodyB directly.
        StaticCompoundRigidBodyGroup* mBodyGroup = nullptr;  // 0x10
        /// Selects the constraint priority (3 when true, 1 when false).
        bool _18 = true;  // 0x18
        /// Whether the constraint can break.
        bool _19 = false;  // 0x19
        /// Impulse at which the constraint breaks, used when _19 is set.
        f32 _1c = 10.0f;  // 0x1c
        bool _20 = true;  // 0x20
        /// The hinge pivots and twist axes in the local space of the two constrained bodies.
        sead::Vector3f mPivotA = sead::Vector3f::zero;  // 0x24
        sead::Vector3f mPivotB = sead::Vector3f::zero;  // 0x30
        sead::Vector3f mAxisA = sead::Vector3f::ez;     // 0x3c
        sead::Vector3f mAxisB = sead::Vector3f::ez;     // 0x48
    };
    KSYS_CHECK_SIZE_NX150(Param, 0x58);

    /// Creates a hinge constraint that connects the bodies in @a param, allocating from @a heap.
    static HingeCs* make(const Param& param, sead::Heap* heap);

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
