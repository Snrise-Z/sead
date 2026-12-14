#pragma once

#include <basis/seadTypes.h>

namespace sead
{
/// Resolves symbols when printing a stack trace.
class StackSymbolResolver
{
public:
    /// Returns whether `addr` lies outside the range covered by the symbol that starts at
    /// `symbol_addr` (or whether there is no such symbol at all).
    static bool isIllegalSymbolAddress(uintptr_t symbol_addr, uintptr_t addr);
};
}  // namespace sead
