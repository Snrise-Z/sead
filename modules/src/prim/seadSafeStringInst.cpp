#include <prim/seadSafeString.h>

namespace sead
{
// SafeStringBase<T>::findIndex is defined inline in the header, but the original binary emits
// out-of-line copies for both character types. Instantiating them here (in a translation unit that
// does not define cNullChar) reproduces the original code generation.
template s32 SafeStringBase<char>::findIndex(const SafeStringBase<char>& str, s32 start_pos) const;
template s32 SafeStringBase<char16>::findIndex(const SafeStringBase<char16>& str,
                                               s32 start_pos) const;

// Likewise, the assignment operators of the wide fixed-size strings are emitted out-of-line.
template WFixedSafeString<3>& WFixedSafeString<3>::operator=(const SafeStringBase<char16>& other);
template WFixedSafeString<8>& WFixedSafeString<8>::operator=(const SafeStringBase<char16>& other);
}  // namespace sead
