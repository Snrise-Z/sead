#pragma once

#include <basis/seadTypes.h>
#include <heap/seadHeap.h>

namespace sead
{
namespace ptcl
{
/// Adapter that lets the SDK's particle system allocate through a sead::Heap.
///
/// The SDK's nn::vfx::Heap destructor is declared out-of-line in this tree, so deriving from it
/// would make the PtclSystem destructor emit spurious destruction calls. Heap is therefore
/// modelled as a stand-alone type (the SDK destructor is empty); Alloc and Free implement the
/// allocation entry points the SDK calls.
class Heap  // 0x10-byte adapter, not a sead::Heap itself
{
public:
    virtual ~Heap() = default;

    virtual void* Alloc(size_t size, size_t alignment);
    virtual void Free(void* ptr);

    sead::Heap* mHeap;  // 0x08
};
static_assert(sizeof(Heap) == 0x10, "sead::ptcl::Heap size mismatch");
}  // namespace ptcl
}  // namespace sead
