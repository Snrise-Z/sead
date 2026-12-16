#pragma once

#include <basis/seadTypes.h>
#include <math/seadVector.h>

namespace sead
{
/// A ray defined by its origin and (unit) direction.
template <typename T>
class Ray
{
public:
    Ray() : mOrigin(T::zero), mDirection(T::zero) {}

    T mOrigin;
    T mDirection;
};

}  // namespace sead
