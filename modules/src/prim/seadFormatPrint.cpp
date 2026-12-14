#include "prim/seadFormatPrint.h"

namespace sead
{
PrintOutput::~PrintOutput() = default;

template <typename T>
void PrintFormatter::out(const T& value, const char* format, PrintOutput* output)
{
    FixedSafeString<32> str;
    s32 length;
    if (format == nullptr)
        length = str.format("%d", value);
    else
        length = str.format(format, value);
    output->write(str.cstr(), length);
}

template void PrintFormatter::out<u32>(const u32&, const char*, PrintOutput*);

template <>
void PrintFormatter::OutImpl<char, SafeStringBase>::out(const SafeStringBase<char>& str,
                                                        const char* format, PrintOutput* output)
{
    outputString_(format, output, str.cstr(), str.calcLength());
}
}  // namespace sead
