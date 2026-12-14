#pragma once

#include <basis/seadTypes.h>

namespace sead
{
/// A sphere defined by its center position and radius.
template <typename T>
struct Sphere
{
    Sphere() = default;
    Sphere(const T& center, f32 radius) : mCenter(center), mRadius(radius) {}

    const T& getCenter() const { return mCenter; }
    void setCenter(const T& center) { mCenter = center; }

    f32 getRadius() const { return mRadius; }
    void setRadius(f32 radius) { mRadius = radius; }

    T mCenter;
    f32 mRadius;
};

}  // namespace sead
