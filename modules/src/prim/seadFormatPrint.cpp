#include "prim/seadFormatPrint.h"

namespace sead
{
PrintOutput::~PrintOutput() = default;

template <>
void PrintFormatter::OutImpl<char, SafeStringBase>::out(const SafeStringBase<char>& str,
                                                        const char* format, PrintOutput* output)
{
    outputString_(format, output, str.cstr(), str.calcLength());
}
}  // namespace sead
