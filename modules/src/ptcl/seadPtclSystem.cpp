#include <cstddef>

#include "ptcl/seadPtclSystem.h"

namespace sead
{
namespace ptcl
{
PtclSystem::~PtclSystem()
{
    static_assert(offsetof(PtclSystem, mHeaps) == 0x1848, "PtclSystem mHeaps offset mismatch");
    static_assert(offsetof(PtclSystem, mDebugState) == 0x2910,
                  "PtclSystem mDebugState offset mismatch");
    static_assert(offsetof(PtclSystem, mCriticalSection) == 0x2950,
                  "PtclSystem mCriticalSection offset mismatch");
}
}  // namespace ptcl
}  // namespace sead
