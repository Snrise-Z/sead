#include "prim/seadFormatPrint.h"

#include <cstring>

#include "prim/seadStringUtil.h"

namespace sead
{
PrintOutput::~PrintOutput() = default;

PrintFormatter::PrintFormatter(const char* formatStr, PrintOutput* output)
    : mFormatStr(formatStr), mPrintOutput(output), mPos(0), mFormatStrLength(0), mX(false)
{
}

void PrintFormatter::flush()
{
    if (mFormatStr == nullptr)
        return;

    mX = false;
    while (mPos < mFormatStrLength)
    {
        char buf[0x20];
        proceedToFormatMark_(buf);
    }
}

// NON_MATCHING: only instruction scheduling, register allocation and the order in which the
// '<' and '@' markers are tested differ; the parsing, control flow and output are identical.
bool PrintFormatter::proceedToFormatMark_(char* buf)
{
    buf[0] = '\0';

    if (mFormatStr == nullptr)
        return false;

    if (mX)
        return true;

    if (mPos >= mFormatStrLength)
        return false;

    const char* p = mFormatStr + mPos;
    s32 i;
    while (true)
    {
        for (i = 0; p[i] != '\0' && p[i] != '%'; i++)
            ;

        if (p[i] == '\0')
        {
            if (i > 0)
            {
                mPrintOutput->write(p, i);
                mPos += i;
            }
            return false;
        }

        if (p[i + 1] == '%')
        {
            mPrintOutput->write(p, i + 1);
            p += i + 2;
            mPos += i + 2;
            continue;
        }

        if (i > 0)
        {
            mPrintOutput->write(p, i);
            mPos += i;
            p += i;
            i = 0;
        }

        break;
    }

    const char markChar = p[1];
    if (markChar == '<')
    {
        mX = true;
        mPos += i + 2;
        return true;
    }

    if (markChar == '@')
    {
        mPos += i + 2;
        return true;
    }

    buf[0] = '%';
    s32 j = i + 1;
    s32 k = i + 2;
    for (;;)
    {
        const char c = p[j];
        switch (c)
        {
        case ' ':
        case '#':
        case '+':
        case '-':
        case '.':
        case 'L':
        case 'h':
        case 'l':
            if (j >= 0x1f)
            {
                buf[0] = '\0';
                mPos = mFormatStrLength;
                return true;
            }

            buf[j] = c;
            j++;
            k++;
            continue;
        default:
            if (('0' <= c && c <= '9') || c == 'z')
            {
                if (j >= 0x1f)
                {
                    buf[0] = '\0';
                    mPos = mFormatStrLength;
                    return true;
                }

                buf[j] = c;
                j++;
                k++;
                continue;
            }

            if (c == '\0')
            {
                buf[0] = '\0';
                mPos = mFormatStrLength;
                return true;
            }

            buf[j] = c;
            buf[k] = '\0';
            mPos += k;
            return true;
        }
    }
}

// NON_MATCHING: only instruction scheduling and register allocation differ; the original places
// the string length fallback out of line while this build keeps it in the branch. Behaviour, loop
// counts and output are identical.
void PrintFormatter::outputString_(const char* format, PrintOutput* output, const char* string,
                                   s32 length)
{
    if (format == nullptr || format[1] == 's')
    {
        output->write(string, length == -1 ? static_cast<s32>(strlen(string)) : length);
        return;
    }

    if (format[strlen(format) - 1] == 's')
    {
        FixedSafeString<128> converted;
        const s32 convertedLen = StringUtil::convertUtf8ToSjis(
            converted.getBuffer(), converted.getBufferSize(), string, -1);
        if (format[1] == '-')
        {
            output->write(string, length == -1 ? static_cast<s32>(strlen(string)) : length);

            s32 padding =
                StringUtil::parseS32(SafeString(format + 2), StringUtil::CardinalNumber::Base10) -
                convertedLen;
            for (s32 i = 0; i < padding; i++)
                output->write(" ", 1);
        }
        else
        {
            s32 padding =
                StringUtil::parseS32(SafeString(format + 1), StringUtil::CardinalNumber::Base10) -
                convertedLen;
            for (s32 i = 0; i < padding; i++)
                output->write(" ", 1);

            output->write(string, length == -1 ? static_cast<s32>(strlen(string)) : length);
        }
        return;
    }

    FixedSafeString<128> formatted;
    const s32 formattedLen = formatted.format(format, string);
    output->write(formatted.cstr(), formattedLen);
}

PrintFormatter& PrintFormatter::operator<<(const char* str)
{
    if (mFormatStr == nullptr)
    {
        mFormatStr = str;
        mFormatStrLength = static_cast<s32>(strlen(str));
    }
    else
    {
        char buf[0x20];
        if (proceedToFormatMark_(buf))
            outputString_(buf[0] == '\0' ? nullptr : buf, mPrintOutput, str, -1);
    }
    return *this;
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
