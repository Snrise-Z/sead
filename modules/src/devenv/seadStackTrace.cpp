#include "devenv/seadStackTrace.h"

#include <devenv/seadStackSymbolResolver.h>
#include <nn/diag.h>

namespace nn::diag
{
// Missing from the pinned NintendoSDK headers.
s32 GetBacktrace(uintptr_t* pBacktrace, s32 count);
}  // namespace nn::diag

namespace sead
{
StackTraceBase::StackTraceBase() = default;

void StackTraceBase::trace(const void*)
{
    clear_();

    uintptr_t buffer[128];
    const size_t count = nn::diag::GetBacktrace(buffer, 128);
    for (size_t i = 0; i < count; i++)
    {
        if (isFull_())
            break;
        push_(buffer[i]);
    }
}

bool StackSymbolResolver::isIllegalSymbolAddress(uintptr_t symbol_addr, uintptr_t addr)
{
    if (symbol_addr == 0)
        return true;
    const u64 symbol_size = nn::diag::GetSymbolSize(symbol_addr);
    return addr - symbol_addr > symbol_size;
}

template class StackTrace<8>;
}  // namespace sead
