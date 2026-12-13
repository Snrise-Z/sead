#include <prim/seadSafeString.h>

namespace sead
{
// These instantiations are emitted to match the original binary; they are otherwise only
// implicitly instantiated by callers.
template class FormatFixedSafeString<4>;
template class FormatFixedSafeString<5>;
template class FormatFixedSafeString<8>;
template class FormatFixedSafeString<25>;
template class FormatFixedSafeString<260>;
}  // namespace sead
