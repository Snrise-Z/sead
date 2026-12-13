#include <codec/seadBase64.h>

namespace sead
{
namespace
{
const char* cEncodeTableStandard =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
const char* cEncodeTableUrlSafe =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

// Returns the 6-bit value of an encoded character, or 0x40 for '=' and any other
// character that is not part of either the standard or the url-safe alphabet.
u8 decodeChar(char c)
{
    u8 ch = static_cast<u8>(c);
    if (static_cast<u32>(ch - 'A') < 26)
        return ch - 'A';
    if (static_cast<u32>(ch - 'a') < 26)
        return ch - 'a' + 26;
    if (static_cast<u32>(ch - '0') < 10)
        return ch - '0' + 52;
    if (ch == '+')
        return 62;
    if (ch == '-')
        return 62;
    if (ch == '/')
        return 63;
    if (ch == '_')
        return 63;
    return 0x40;
}
}  // namespace

// NON_MATCHING: register allocation and basic-block order only; the two remainder cases are laid
// out in the opposite order.
void Base64::encode(char* dst, const void* src, size_t length, bool url_safe)
{
    const char* table = url_safe ? cEncodeTableUrlSafe : cEncodeTableStandard;
    const u8* data = static_cast<const u8*>(src);

    size_t whole = length / 3 * 3;
    size_t i = 0;
    while (i < whole)
    {
        dst[0] = table[data[i] >> 2];
        dst[1] = table[((data[i] & 3) << 4) | (data[i + 1] >> 4)];
        dst[2] = table[((data[i + 1] & 0xf) << 2) | (data[i + 2] >> 6)];
        dst[3] = table[data[i + 2] & 0x3f];
        dst += 4;
        i += 3;
    }
    data += i;

    size_t remainder = (length - whole) & 3;
    if (remainder == 1)
    {
        dst[0] = table[data[0] >> 2];
        dst[1] = table[(data[0] & 3) << 4];
        dst[2] = '=';
        dst[3] = '=';
    }
    else if (remainder == 2)
    {
        dst[0] = table[data[0] >> 2];
        dst[1] = table[((data[0] & 3) << 4) | (data[1] >> 4)];
        dst[2] = table[(data[1] & 0xf) << 2];
        dst[3] = '=';
    }
}

// NON_MATCHING: instruction selection only; the output bit fields are assembled with a slightly
// different expression and the destination bound checks are scheduled differently.
bool Base64::decode(void* dst, size_t dst_size, const char* src, size_t src_size,
                    size_t* decoded_size)
{
    u8* out = static_cast<u8*>(dst);
    const char* p = src;
    size_t read = 0;
    size_t written = 0;

    while (read < src_size)
    {
        // Consecutive encoded lines may be separated by line breaks; skip up to two
        // control characters in front of every group.
        if (static_cast<u8>(*p) <= 0x1f)
        {
            ++p;
            ++read;
            if (read >= src_size)
                break;
            if (static_cast<u8>(*p) <= 0x1f)
            {
                ++p;
                ++read;
                if (read >= src_size)
                    break;
            }
        }

        if (read + 4 > src_size)
            return false;
        read += 4;

        u8 v0 = decodeChar(p[0]);
        u8 v1 = decodeChar(p[1]);
        u8 v2 = decodeChar(p[2]);
        u8 v3 = decodeChar(p[3]);
        p += 4;

        if (written >= dst_size)
            return false;
        out[written++] = ((v1 & 0x3f) >> 4) | (v0 << 2);

        if (v2 == 0x40)
            continue;
        if (written >= dst_size)
            return false;
        out[written++] = ((v2 & 0x7f) >> 2) | ((v1 & 0x3f) << 4);

        if (v3 == 0x40)
            continue;
        if (written >= dst_size)
            return false;
        out[written++] = (v3 & 0x7f) | ((v2 & 0x7f) << 6);
    }

    if (decoded_size)
        *decoded_size = written;
    return true;
}
}  // namespace sead
