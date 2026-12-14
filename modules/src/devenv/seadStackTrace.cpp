#include "devenv/seadStackTrace.h"

#include <devenv/seadStackSymbolResolver.h>
#include <nn/diag.h>

namespace sead
{
StackTraceBase::StackTraceBase() = default;

bool StackSymbolResolver::isIllegalSymbolAddress(uintptr_t symbol_addr, uintptr_t addr)
{
    if (symbol_addr == 0)
        return true;
    const u64 symbol_size = nn::diag::GetSymbolSize(symbol_addr);
    return addr - symbol_addr > symbol_size;
}

template class StackTrace<8>;
}  // namespace sead
