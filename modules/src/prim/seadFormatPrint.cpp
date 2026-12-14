#include "prim/seadFormatPrint.h"

namespace sead
{
PrintOutput::~PrintOutput() = default;

PrintFormatter::PrintFormatter(const char* formatStr, PrintOutput* output)
    : mFormatStr(formatStr), mPrintOutput(output), mPos(0), mFormatStrLength(0), mX(false)
{
}

StringPrintOutput::StringPrintOutput(BufferedSafeString* buffer) : mBuffer(buffer), mPos(0) {}

// NON_MATCHING: the original keeps the position in a 32-bit register and sign-extends it only
// for the pointer arithmetic, while this build sign-extends it up front and materialises the
// remaining size before the bounds check; the behaviour is identical.
void StringPrintOutput::write(const char* string, s32 size)
{
    BufferedSafeString span(mBuffer->getBuffer() + mPos, mBuffer->getBufferSize() - mPos);
    mPos += span.copy(string, size);
}

StringCutOffPrintOutput::StringCutOffPrintOutput(BufferedSafeString* buffer)
    : mBuffer(buffer), mPos(0)
{
}

// NON_MATCHING: see StringPrintOutput::write.
void StringCutOffPrintOutput::write(const char* string, s32 size)
{
    BufferedSafeString span(mBuffer->getBuffer() + mPos, mBuffer->getBufferSize() - mPos);
    mPos += span.cutOffCopy(string, size);
}

StringPrintFormatter::StringPrintFormatter(BufferedSafeString* string)
    : PrintFormatter(nullptr, &mOutput), mOutput(string)
{
    string->clear();
}

StringCutOffPrintFormatter::StringCutOffPrintFormatter(BufferedSafeString* string)
    : PrintFormatter(nullptr, &mOutput), mOutput(string)
{
    string->clear();
}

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
