#pragma once

#include <basis/seadTypes.h>

namespace nn
{
namespace vfx
{
class Heap;
}  // namespace vfx
}  // namespace nn

namespace sead
{
namespace ptcl
{
/// Wrapper around the SDK's particle heap.
///
/// The SDK's nn::vfx::Heap destructor is declared out-of-line in this tree, so deriving from it
/// would make the PtclSystem destructor emit spurious destruction calls.  Heap is therefore
/// modelled with a trivial destructor (the SDK destructor is empty).
class Heap  // distinct from sead::Heap: this wraps nn::vfx::Heap and is only 0x10 bytes
{
public:
    virtual ~Heap() = default;

    // TODO: Alloc/Free cannot be implemented until nn::vfx::Heap declares its virtuals.

    nn::vfx::Heap* mHeap;  // 0x08
};
}  // namespace ptcl
}  // namespace sead
