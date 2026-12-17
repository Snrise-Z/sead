#pragma once

#include <math/seadVector.h>
#include <prim/seadRuntimeTypeInfo.h>

namespace sead
{
class Heap;

class DisplayBuffer
{
    SEAD_RTTI_BASE(DisplayBuffer)
public:
    DisplayBuffer() : mVirtualSize(0.0f, 0.0f) {}

    virtual void initializeImpl_(Heap* heap) = 0;

    const Vector2f& getVirtualSize() const { return mVirtualSize; }

private:
    Vector2f mVirtualSize;  // 0x08
};
static_assert(sizeof(DisplayBuffer) == 0x10);

}  // namespace sead
