#include "stream/seadStreamFormat.h"

#include <cstdio>

#include "codec/seadBase64.h"
#include "math/seadMathCalcCommon.h"
#include "prim/seadScopedLock.h"
#include "prim/seadStringUtil.h"
#include "stream/seadStreamSrc.h"
#include "thread/seadMutex.h"

namespace sead
{
namespace
{
FixedSafeString<1024> sBuffer;
Mutex sMutex;
}  // namespace

u8 BinaryStreamFormat::readU8(StreamSrc* src, Endian::Types endian)
{
    u8 rawValue = 0;
    src->read(&rawValue, sizeof(u8));
    return Endian::toHostU8(endian, rawValue);
}

u16 BinaryStreamFormat::readU16(StreamSrc* src, Endian::Types endian)
{
    u16 rawValue = 0;
    src->read(&rawValue, sizeof(u16));
    return Endian::toHostU16(endian, rawValue);
}

u32 BinaryStreamFormat::readU32(StreamSrc* src, Endian::Types endian)
{
    u32 rawValue = 0;
    src->read(&rawValue, sizeof(u32));
    return Endian::toHostU32(endian, rawValue);
}

u64 BinaryStreamFormat::readU64(StreamSrc* src, Endian::Types endian)
{
    u64 rawValue = 0;
    src->read(&rawValue, sizeof(u64));
    return Endian::toHostU64(endian, rawValue);
}

s8 BinaryStreamFormat::readS8(StreamSrc* src, Endian::Types endian)
{
    s8 rawValue = 0;
    src->read(&rawValue, sizeof(s8));
    return Endian::toHostU8(endian, rawValue);
}

s16 BinaryStreamFormat::readS16(StreamSrc* src, Endian::Types endian)
{
    s16 rawValue = 0;
    src->read(&rawValue, sizeof(s16));
    return Endian::toHostU16(endian, rawValue);
}

s32 BinaryStreamFormat::readS32(StreamSrc* src, Endian::Types endian)
{
    s32 rawValue = 0;
    src->read(&rawValue, sizeof(s32));
    return Endian::toHostU32(endian, rawValue);
}

s64 BinaryStreamFormat::readS64(StreamSrc* src, Endian::Types endian)
{
    s64 rawValue = 0;
    src->read(&rawValue, sizeof(s64));
    return Endian::toHostU64(endian, rawValue);
}

f32 BinaryStreamFormat::readF32(StreamSrc* src, Endian::Types endian)
{
    u32 rawValue = 0;
    src->read(&rawValue, sizeof(f32));
    return Endian::toHostF32(endian, &rawValue);
}

// NOTE: Leaves higher bits of last byte of data at their previous value
void BinaryStreamFormat::readBit(StreamSrc* src, void* data, u32 bits)
{
    u8* dataU8 = static_cast<u8*>(data);

    u32 size = bits / 8;
    src->read(dataU8, size);
    bits -= size * 8;

    if (bits <= 0)
        return;

    u8 lastByte;
    src->read(&lastByte, 1);

    u8 mask = 0xFF << bits;
    dataU8[size] &= mask;
    dataU8[size] |= lastByte & ~mask;
}

// NOTE: If size > str->getBufferSize(), it wraps around and starts reading to the start again.
// if size > str->getBufferSize()*2, the second iteration continues writing out-of-bounds.
void BinaryStreamFormat::readString(StreamSrc* src, BufferedSafeString* str, u32 size)
{
    u32 remainingSize = 0;
    if (size > (u32)str->getBufferSize())
    {
        remainingSize = size - str->getBufferSize();
        size = str->getBufferSize();
    }

    src->read(str->getBuffer(), size);

    if (size + 1 < (u32)str->getBufferSize())
        str->trim(size);
    else
        str->trim(str->getBufferSize() - 1);

    if (remainingSize != 0)
        src->read(str->getBuffer(), remainingSize);
}

u32 BinaryStreamFormat::readMemBlock(StreamSrc* src, void* buffer, u32 size)
{
    return src->read(buffer, size);
}

void BinaryStreamFormat::writeU8(StreamSrc* src, Endian::Types endian, u8 value)
{
    u8 rawValue = Endian::fromHostU8(endian, value);
    src->write(&rawValue, sizeof(u8));
}

void BinaryStreamFormat::writeU16(StreamSrc* src, Endian::Types endian, u16 value)
{
    u16 rawValue = Endian::fromHostU16(endian, value);
    src->write(&rawValue, sizeof(u16));
}

void BinaryStreamFormat::writeU32(StreamSrc* src, Endian::Types endian, u32 value)
{
    u32 rawValue = Endian::fromHostU32(endian, value);
    src->write(&rawValue, sizeof(u32));
}

void BinaryStreamFormat::writeU64(StreamSrc* src, Endian::Types endian, u64 value)
{
    u64 rawValue = Endian::fromHostU64(endian, value);
    src->write(&rawValue, sizeof(u64));
}

void BinaryStreamFormat::writeS8(StreamSrc* src, Endian::Types endian, s8 value)
{
    s8 rawValue = Endian::fromHostS8(endian, value);
    src->write(&rawValue, sizeof(s8));
}

void BinaryStreamFormat::writeS16(StreamSrc* src, Endian::Types endian, s16 value)
{
    s16 rawValue = Endian::fromHostS16(endian, value);
    src->write(&rawValue, sizeof(s16));
}

void BinaryStreamFormat::writeS32(StreamSrc* src, Endian::Types endian, s32 value)
{
    s32 rawValue = Endian::fromHostS32(endian, value);
    src->write(&rawValue, sizeof(s32));
}

void BinaryStreamFormat::writeS64(StreamSrc* src, Endian::Types endian, s64 value)
{
    s64 rawValue = Endian::fromHostS64(endian, value);
    src->write(&rawValue, sizeof(s64));
}

void BinaryStreamFormat::writeF32(StreamSrc* src, Endian::Types endian, f32 value)
{
    u32 rawValue = Endian::fromHostF32(endian, &value);
    src->write(&rawValue, sizeof(f32));
}

// NOTE: Writes extra bits in last byte into stream normally
void BinaryStreamFormat::writeBit(StreamSrc* src, const void* data, u32 bits)
{
    const u8* dataU8 = static_cast<const u8*>(data);

    u8 size = bits / 8;
    src->write(dataU8, size);

    if (size * 8 == bits)
        return;

    const u8& lastByte = dataU8[size];
    src->write(&lastByte, 1);
}

void BinaryStreamFormat::writeString(StreamSrc* src, const SafeString& str, u32 size)
{
    u32 strSize = str.calcLength();
    if (strSize > size)
        strSize = size;

    src->write(str.cstr(), strSize);

    char nullchar = '\0';
    for (; strSize < size; strSize++)
        src->write(&nullchar, 1);
}

void BinaryStreamFormat::writeMemBlock(StreamSrc* src, const void* buffer, u32 size)
{
    src->write(buffer, size);
}

void BinaryStreamFormat::skip(StreamSrc* src, u32 offset)
{
    src->skip(offset);
}

void BinaryStreamFormat::rewind(StreamSrc* src)
{
    src->rewind();
}

TextStreamFormat::TextStreamFormat() : mSeparator(" \t\r\n") {}

TextStreamFormat::~TextStreamFormat() = default;

u8 TextStreamFormat::readU8(StreamSrc* src, Endian::Types)
{
    ScopedLock<Mutex> lock(&sMutex);

    u8 value = 0;
    getNextData_(src);
    StringUtil::tryParseU8(&value, sBuffer.cstr(), StringUtil::CardinalNumber::BaseAuto);

    return value;
}

u16 TextStreamFormat::readU16(StreamSrc* src, Endian::Types)
{
    ScopedLock<Mutex> lock(&sMutex);

    u16 value = 0;
    getNextData_(src);
    StringUtil::tryParseU16(&value, sBuffer.cstr(), StringUtil::CardinalNumber::BaseAuto);

    return value;
}

u32 TextStreamFormat::readU32(StreamSrc* src, Endian::Types)
{
    ScopedLock<Mutex> lock(&sMutex);

    u32 value = 0;
    getNextData_(src);
    StringUtil::tryParseU32(&value, sBuffer.cstr(), StringUtil::CardinalNumber::BaseAuto);

    return value;
}

u64 TextStreamFormat::readU64(StreamSrc* src, Endian::Types)
{
    ScopedLock<Mutex> lock(&sMutex);

    u64 value = 0;
    getNextData_(src);
    StringUtil::tryParseU64(&value, sBuffer.cstr(), StringUtil::CardinalNumber::BaseAuto);

    return value;
}

s8 TextStreamFormat::readS8(StreamSrc* src, Endian::Types)
{
    ScopedLock<Mutex> lock(&sMutex);

    s8 value = 0;
    getNextData_(src);
    StringUtil::tryParseS8(&value, sBuffer.cstr(), StringUtil::CardinalNumber::BaseAuto);

    return value;
}

s16 TextStreamFormat::readS16(StreamSrc* src, Endian::Types)
{
    ScopedLock<Mutex> lock(&sMutex);

    s16 value = 0;
    getNextData_(src);
    StringUtil::tryParseS16(&value, sBuffer.cstr(), StringUtil::CardinalNumber::BaseAuto);

    return value;
}

s32 TextStreamFormat::readS32(StreamSrc* src, Endian::Types)
{
    ScopedLock<Mutex> lock(&sMutex);

    s32 value = 0;
    getNextData_(src);
    StringUtil::tryParseS32(&value, sBuffer.cstr(), StringUtil::CardinalNumber::BaseAuto);

    return value;
}

s64 TextStreamFormat::readS64(StreamSrc* src, Endian::Types)
{
    ScopedLock<Mutex> lock(&sMutex);

    s64 value = 0;
    getNextData_(src);
    StringUtil::tryParseS64(&value, sBuffer.cstr(), StringUtil::CardinalNumber::BaseAuto);

    return value;
}

f32 TextStreamFormat::readF32(StreamSrc* src, Endian::Types)
{
    ScopedLock<Mutex> lock(&sMutex);

    f32 value = 0.0f;
    getNextData_(src);
    if (sBuffer.calcLength() != 0)
        sscanf(sBuffer.cstr(), "%f", &value);

    return value;
}

// NON_MATCHING: basic block ordering and value tracking differ only; the control flow and every
// buffer access are identical to the original.
void TextStreamFormat::getNextData_(StreamSrc* src)
{
    sBuffer.clear();

    char c;
    if (src->read(&c, sizeof(c)) == 0)
        return;

    char prev = '\0';
    s32 length = 0;
    bool inQuote = false;

    do
    {
        bool process = false;
        if (prev == '\0')
            process = true;
        else if (c == prev)
        {
            if (prev == '*')
                prev = '/';
            else
            {
                c = mSeparator[0];
                process = true;
            }
        }
        else
        {
            prev = prev == '/' ? '*' : prev;
        }

        if (process)
        {
            if (inQuote)
            {
                if (c == '"')
                {
                    if (length < 2)
                        return;
                    if (sBuffer[length - 1] != '\\')
                        return;
                    sBuffer.copyAt(length - 1, "\"", 1);
                }
                else
                {
                    sBuffer.append(c);
                    length++;
                }
                prev = '\0';
            }
            else if (length == 0 && c == '"')
            {
                length = 0;
                inQuote = true;
                prev = '\0';
            }
            else if (mSeparator.include(c) || c == '\0')
            {
                if (!sBuffer.isEmpty())
                    return;
                inQuote = false;
                prev = '\0';
            }
            else
            {
                sBuffer.append(c);

                if (sBuffer[length] == '#')
                {
                    sBuffer.trim(length);
                    prev = '\n';
                }
                else
                {
                    prev = '\0';
                    length++;
                }

                if (length >= 2 && sBuffer[length - 2] == '/')
                {
                    if (sBuffer[length - 1] == '/')
                    {
                        sBuffer.trim(length - 2);
                        length -= 2;
                        prev = '\n';
                    }
                    else if (sBuffer[length - 1] == '*')
                    {
                        sBuffer.trim(length - 2);
                        length -= 2;
                        prev = '*';
                    }
                }
            }
        }

        if (src->read(&c, sizeof(c)) == 0)
            break;
    } while (true);
}

void TextStreamFormat::readString(StreamSrc* src, BufferedSafeString* str, u32)
{
    ScopedLock<Mutex> lock(&sMutex);

    getNextData_(src);
    str->copy(sBuffer);
}

// NON_MATCHING: the compiler coalesces the redundant string termination check and sets up the
// arguments in a different order; the logic is identical.
u32 TextStreamFormat::readMemBlock(StreamSrc* src, void* buffer, u32 size)
{
    ScopedLock<Mutex> lock(&sMutex);

    getNextData_(src);

    u32 strSize = sBuffer.calcLength();
    size_t decodedSize = 0;
    const char* str = sBuffer.cstr();
    Base64::decode(buffer, size, str, strSize, &decodedSize);

    return static_cast<u32>(decodedSize);
}

// NON_MATCHING: the inlined string prefix check and the way the bit accumulator is built differ;
// the logic and output bytes are identical.
void TextStreamFormat::readBit(StreamSrc* src, void* data, u32 bits)
{
    ScopedLock<Mutex> lock(&sMutex);

    getNextData_(src);

    SafeString str = sBuffer;
    if (str.startsWith("0b"_str))
        str = str.getPart(2);

    s32 length = str.calcLength();
    if (bits == 0)
        return;

    u8* dst = static_cast<u8*>(data);
    u32 bitIndex = 0;
    s32 charIndex = 0;
    u8 value = 0;
    do
    {
        value = (str[charIndex] == '1') | (value << 1);
        bitIndex++;
        if ((bitIndex & 7) == 0)
        {
            dst[(bitIndex >> 3) - 1] = value;
            value = 0;
        }
        charIndex++;
    } while (bitIndex < bits && charIndex != length + 1);

    if ((bitIndex & 7) != 0)
    {
        u32 shift = bitIndex & 7;
        dst[bitIndex >> 3] =
            static_cast<u8>((dst[bitIndex >> 3] & static_cast<u8>(0xFF << shift)) | value);
    }
}

void TextStreamFormat::writeU8(StreamSrc* src, Endian::Types, u8 value)
{
    FixedSafeString<32> str;
    str.format("%u", value);

    u32 strSize = str.calcLength();
    src->write(str.cstr(), strSize);
    src->write(mSeparator.cstr(), 1);
}

}  // namespace sead
