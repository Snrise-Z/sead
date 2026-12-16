#include <prim/seadLongBitFlag.h>

namespace sead
{
// LongBitFlag<T>::countOnBit is defined inline in the header, but the original binary emits an
// out-of-line copy for the 512-bit flag set. Instantiating it here reproduces that copy.
template int LongBitFlag<512>::countOnBit() const;
}  // namespace sead
