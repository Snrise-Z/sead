#pragma once

#include <basis/seadTypes.h>
#include <math/seadVector.h>

namespace sead
{
/// A plane defined by its (unit) normal and the distance from the origin.
template <typename T>
struct Plane3
{
    using Vector3 = sead::Vector3<T>;

    Plane3() = default;
    Plane3(const Vector3& normal, T dist) : mNormal(normal), mDist(dist) {}

    const Vector3& getNormal() const { return mNormal; }
    void setNormal(const Vector3& normal) { mNormal = normal; }

    T getDist() const { return mDist; }
    void setDist(T dist) { mDist = dist; }

    Vector3 mNormal;
    T mDist;
};

typedef Plane3<f32> Plane3f;

}  // namespace sead
