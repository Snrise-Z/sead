#include "prim/seadXmlDocument.h"

#include <cstring>

#include "Game/seadXmlElement.h"
#include "codec/seadBase64.h"
#include "heap/seadHeap.h"
#include "heap/seadHeapMgr.h"
#include "stream/seadStream.h"

namespace sead
{
const char* const cEntityNameTable[] = {"lt", "gt", "amp", "apos", "quot"};
const char* const cEntityValueTable[] = {"<", ">", "&", "'", "\""};

const char* const* sEntityNames = cEntityNameTable;
const char* const* sEntityValues = cEntityValueTable;
s32 sEntityCount = 5;

namespace
{
// Reads one character at a time from the stream and compares them with str.
bool readEqualString_(ReadStream* stream, const SafeString& str)
{
    const char* const chars = str.cstr();
    const s32 length = str.calcLength();
    for (s32 i = 0; i < length; ++i)
    {
        if (stream->readU8() != chars[i])
            return false;
    }
    return true;
}

// Converts a single hexadecimal digit; characters outside the range yield 0.
u32 hexCharToValue(char c)
{
    if (c >= '0' && c <= '9')
        return static_cast<u32>(c - '0');
    if (c >= 'A' && c <= 'F')
        return static_cast<u32>(c - 'A') + 10;
    if (c >= 'a' && c <= 'f')
        return static_cast<u32>(c - 'a') + 10;
    return 0;
}

// Writes value as UTF-8 at dst and returns the number of bytes written.
u32 writeUtf8(char* dst, u32 value)
{
    if (value < 0x80)
    {
        dst[0] = static_cast<char>(value);
        return 1;
    }

    if (value < 0x800)
    {
        dst[0] = static_cast<char>(0xc0 | (value >> 6));
        dst[1] = static_cast<char>(0x80 | (value & 0x3f));
        return 2;
    }

    if (value < 0x10000)
    {
        dst[0] = static_cast<char>(0xe0 | (value >> 12));
        dst[1] = static_cast<char>(0x80 | ((value >> 6) & 0x3f));
        dst[2] = static_cast<char>(0x80 | (value & 0x3f));
        return 3;
    }

    dst[0] = '?';
    return 1;
}

// Deletes an XmlElement and all of its children/siblings.
void deleteElementTree_(XmlElement* element)
{
    if (!element)
        return;

    XmlElement* child = element->getChild();
    if (child)
        deleteElementTree_(child);

    XmlElement* next = element->getNext();
    if (next)
        deleteElementTree_(next);

    element->clearLinks();
    delete element;
}
}  // namespace

XmlDocument::~XmlDocument()
{
    if (mRootElement)
    {
        deleteElementTree_(mRootElement);
        mRootElement = nullptr;
    }

    mEntityList.freeBuffer();
}

void XmlDocument::resetEntity_(Heap* heap)
{
    mEntityList.freeBuffer();
    mEntityList.allocBuffer(sEntityCount, heap);
    mEntityList.clear();

    for (u32 i = 0; i < static_cast<u32>(sEntityCount); i++)
    {
        Entity* entity = mEntityList.emplaceBack();
        entity->mName.copy(sEntityNames[i]);
        entity->mValue.copy(sEntityValues[i]);
    }
}

bool XmlDocument::addEntity(const SafeString& name, const SafeString& value)
{
    if (mEntityList.isFull())
        return false;

    for (Entity& entity : mEntityList)
    {
        if (entity.mName == name)
        {
            entity.mValue.copy(value);
            return true;
        }
    }

    Entity* entity = mEntityList.emplaceBack();
    entity->mName.copy(name);
    entity->mValue.copy(value);
    return true;
}

// NON_MATCHING: codegen only: the copy-back loop re-tests the entity list for fullness, which the
// original compiler determined to be redundant, and the buffer size multiplication and stack slot
// assignments are scheduled differently. The logic is identical.
void XmlDocument::expandEntityList(s32 size, Heap* heap)
{
    if (!heap)
        heap = mHeap;

    if (!mEntityList.isBufferReady())
    {
        mEntityList.allocBuffer(size, heap);
        return;
    }

    if (size <= mEntityList.size())
        return;

    ObjList<Entity> temp;
    // Temporary storage: the original allocates it with the sign of the alignment flipped.
    temp.allocBuffer(mEntityList.size(), heap, -static_cast<s32>(sizeof(void*)));

    for (Entity& entity : mEntityList)
    {
        Entity* e = temp.emplaceBack();
        e->mName.copy(entity.mName);
        e->mValue.copy(entity.mValue);
    }

    mEntityList.freeBuffer();
    mEntityList.allocBuffer(size, heap);

    for (Entity& entity : temp)
    {
        Entity* e = mEntityList.emplaceBack();
        e->mName.copy(entity.mName);
        e->mValue.copy(entity.mValue);
    }

    temp.freeBuffer();
}

// NON_MATCHING: codegen only: the entity-list walk is unrolled with a separate zero-count entry
// test instead of a decrement-and-test, which shifts the register allocation and instruction
// scheduling; the logic and instruction count are otherwise identical.
bool XmlDocument::save(WriteStream* stream, Heap* heap, bool flag, XmlElement* element) const
{
    stream->setMode(Stream::Modes::Binary);

    if (!element)
    {
        element = mRootElement;
        if (!element)
            return false;
    }

    const s32 extra_entity_num = mEntityList.size() - sEntityCount;

    if (flag)
    {
        const u8 entity_num = static_cast<u8>(extra_entity_num);
        stream->writeMemBlock(&entity_num, 1);

        if (extra_entity_num > 0)
        {
            auto it = mEntityList.begin();
            for (s32 i = 0; i < sEntityCount; ++i)
                ++it;

            for (; it != mEntityList.end(); ++it)
            {
                const Entity& entity = *it;
                u8 length = static_cast<u8>(entity.mName.calcLength());
                stream->writeMemBlock(&length, 1);
                stream->writeMemBlock(entity.mName.cstr(), length);

                length = static_cast<u8>(entity.mValue.calcLength());
                stream->writeMemBlock(&length, 1);
                stream->writeMemBlock(entity.mValue.cstr(), length);
            }
        }

        writeXmlInstanceAsBinary_(stream, element);
    }
    else
    {
        const SafeString xml_declaration("<?xml version=\"1.0\" encoding=\"utf-8\"?>\n");
        stream->writeString(xml_declaration, xml_declaration.calcLength());

        if (extra_entity_num > 0)
        {
            const SafeString doctype("<!DOCTYPE doc[\n");
            stream->writeString(doctype, doctype.calcLength());

            auto it = mEntityList.begin();
            for (s32 i = 0; i < sEntityCount; ++i)
                ++it;

            for (; it != mEntityList.end(); ++it)
            {
                const Entity& entity = *it;
                FixedSafeString<150> str;
                str.format("<!ENTITY %s \"%s\">\n", entity.mName.cstr(), entity.mValue.cstr());
                stream->writeString(str, str.calcLength());
            }

            const SafeString doctype_end("]>\n");
            stream->writeString(doctype_end, doctype_end.calcLength());
        }

        writeXmlInstanceAsText_(stream, element, 0, mVersion, heap);
    }

    stream->flush();
    return true;
}

// NON_MATCHING: codegen only: instruction scheduling, basic-block ordering and register allocation
// differ (the closing-tag epilogue is merged differently); the logic is identical.
void XmlDocument::writeXmlInstanceAsText_(WriteStream* stream, XmlElement* element, s32 depth,
                                          u32 version, Heap* heap)
{
    if (!element)
        return;

    const bool has_name = !element->mName.isEmpty();

    if (has_name)
    {
        for (s32 i = 0; i < depth; ++i)
            stream->writeU8('\t');

        stream->writeU8('<');
        stream->writeString(element->mName, element->mName.calcLength());
        writeXmlAttributes_(stream, element);
    }

    if (element->getChild())
    {
        stream->writeString(">\n", 2);

        writeXmlInstanceAsText_(stream, element->getChild(), depth + 1, version, heap);

        // A leaf sibling is written inline (the original behaves the same way): only siblings that
        // have children are recursed into.
        for (XmlElement* sibling = element->getChild()->getNext(); sibling;
             sibling = sibling->getNext())
        {
            if (sibling->getChild())
            {
                writeXmlInstanceAsText_(stream, sibling, depth + 1, version, heap);
                continue;
            }

            const bool sibling_has_name = !sibling->mName.isEmpty();
            if (sibling_has_name)
            {
                for (s32 i = 0; i < depth + 1; ++i)
                    stream->writeU8('\t');

                stream->writeU8('<');
                stream->writeString(sibling->mName, sibling->mName.calcLength());
                writeXmlAttributes_(stream, sibling);
            }

            if (!sibling->mContent)
            {
                if (!sibling_has_name)
                    continue;
                stream->writeString("/>", 2);
            }
            else if (!sibling_has_name)
            {
                for (s32 i = 0; i < depth + 1; ++i)
                    stream->writeU8('\t');

                writeXmlContent_(stream, sibling, sibling->mType, version, heap);
            }
            else
            {
                stream->writeU8('>');
                writeXmlContent_(stream, sibling, sibling->mType, version, heap);
                stream->writeString("</", 2);
                stream->writeString(sibling->mName, sibling->mName.calcLength());
                stream->writeU8('>');
            }

            stream->writeU8('\n');
        }

        if (!has_name)
            return;

        for (s32 i = 0; i < depth; ++i)
            stream->writeU8('\t');

        stream->writeString("</", 2);
        stream->writeString(element->mName, element->mName.calcLength());
        stream->writeU8('>');
    }
    else if (!element->mContent)
    {
        if (!has_name)
            return;

        stream->writeString("/>", 2);
    }
    else if (!has_name)
    {
        for (s32 i = 0; i < depth; ++i)
            stream->writeU8('\t');

        writeXmlContent_(stream, element, element->mType, version, heap);
    }
    else
    {
        stream->writeU8('>');
        writeXmlContent_(stream, element, element->mType, version, heap);
        stream->writeString("</", 2);
        stream->writeString(element->mName, element->mName.calcLength());
        stream->writeU8('>');
    }

    stream->writeU8('\n');
}

// Writes the content of an element, either as a CDATA section, as base64-encoded binary data or as
// plain text with the characters that are special in XML replaced by entity references.
void XmlDocument::writeXmlContent_(WriteStream* stream, const XmlElement* element,
                                   XmlElement::ElementType type, u32 version, Heap* heap)
{
    if (!element->mContent)
        return;

    if (type == XmlElement::ElementType::CData)
    {
        stream->writeString("<![CDATA[", 9);
        stream->writeMemBlock(element->mContent, element->mContentSize);
        stream->writeString("]]>", 3);
        return;
    }

    if (type == XmlElement::ElementType::Binary)
    {
        const u32 size = element->mContentSize;
        const u32 encoded_size = (size / 3 + (size % 3 != 0 ? 1 : 0)) * 4;
        if (encoded_size > version)
            return;

        char* const buffer = new (heap, -8) char[encoded_size];
        Base64::encode(buffer, element->mContent, element->mContentSize, false);

        stream->writeString("<![CDATA[<!BASE64[", 18);
        stream->writeMemBlock(buffer, encoded_size);
        stream->writeString("]>]]>", 5);

        delete[] buffer;
        return;
    }

    const char* const content = element->getContentString().cstr();
    const s32 length = element->getContentString().calcLength();
    if (length < 1)
    {
        stream->writeMemBlock(element->mContent, element->mContentSize);
        return;
    }

    // Count the characters that have to be replaced by an entity reference.
    s32 replace_num = 0;
    for (s32 i = 0; i < length; ++i)
    {
        for (u32 j = 0; j < static_cast<u32>(sEntityCount); ++j)
        {
            if (sEntityValues[j][0] != content[i])
                continue;

            ++replace_num;
            break;
        }
    }

    if (replace_num == 0)
    {
        stream->writeMemBlock(element->mContent, element->mContentSize);
        return;
    }

    char* const buffer = new (heap, -8) char[length + replace_num * 5];
    s32 i = 0;
    s32 out = 0;
    do
    {
        char c = content[i];

        // A doubled ampersand is written as a single literal ampersand.
        if (c == '&' && content[i + 1] == '&')
        {
            buffer[out++] = '&';
            ++i;
            continue;
        }

        // A character that is found in the entity value table is replaced by the corresponding
        // entity reference, &name;.
        bool replaced = false;
        for (u32 j = 0; j < static_cast<u32>(sEntityCount); ++j)
        {
            if (sEntityValues[j][0] != c)
                continue;

            buffer[out++] = '&';
            const s32 name_length = SafeString(sEntityNames[j]).calcLength();
            for (s32 k = 0; k < name_length; ++k)
                buffer[out++] = sEntityNames[j][k];
            buffer[out++] = ';';
            replaced = true;
            break;
        }

        if (!replaced)
            buffer[out++] = c;
    } while (++i < length);

    buffer[out] = SafeString::cNullChar;
    stream->writeMemBlock(buffer, out);
    delete[] buffer;
}

// NON_MATCHING: codegen only: register allocation, stack-slot assignment and instruction scheduling
// differ; the logic is identical.
void XmlDocument::parseXml_(ReadStream* stream, Heap* heap, bool flag)
{
    if (mRootElement)
    {
        deleteElementTree_(mRootElement);
        mRootElement = nullptr;
    }

    stream->setMode(Stream::Modes::Binary);
    stream->rewind();

    if (flag)
    {
        FixedSafeString<8> name;
        FixedSafeString<128> value;
        u8 entity_num = 0;
        u8 length = 0;

        if (stream->readMemBlock(&entity_num, 1) == 0)
            return;

        resetEntity_(heap);
        expandEntityList(entity_num, heap);

        for (u8 i = 0; i < entity_num; ++i)
        {
            if (stream->readMemBlock(&length, 1) == 0)
                return;

            u32 read_size = stream->readMemBlock(name.getBuffer(), length);
            if (read_size < length)
                return;
            if (static_cast<s32>(length) < name.getBufferSize())
                name.getBuffer()[length] = SafeString::cNullChar;
            else
                name.cstr();

            if (stream->readMemBlock(&length, 1) == 0)
                return;

            read_size = stream->readMemBlock(value.getBuffer(), length);
            if (read_size < length)
                return;
            if (static_cast<s32>(length) < value.getBufferSize())
                value.getBuffer()[length] = SafeString::cNullChar;
            else
                value.cstr();

            addEntity(name, value);
        }

        XmlElement* element = new (heap) XmlElement();
        FixedSafeString<1024> name_buffer;
        FixedSafeString<1024> value_buffer;
        parseXmlInstanceAsBinary_(element, stream, heap, &name_buffer, &value_buffer);
        mRootElement = element;
    }
    else
    {
        mNameBuffer = new (heap, -8) u8[mVersion];
        mElementStack = new (heap, -8) u8[mVersion];
        mContentBuffer = new (heap, -8) u8[mVersion];

        resetEntity_(heap);

        const s32 declare_length = parseXmlDeclare_(stream, heap);
        if (declare_length >= 0)
        {
            stream->rewind();
            stream->skip(static_cast<u32>(declare_length));
            mRootElement = parseXmlInstance_(stream, heap);
        }

        if (mNameBuffer)
            delete mNameBuffer;
        mNameBuffer = nullptr;

        if (mElementStack)
            delete mElementStack;
        mElementStack = nullptr;

        if (mContentBuffer)
            delete mContentBuffer;
        mContentBuffer = nullptr;
    }
}

// NON_MATCHING: codegen only: register allocation, stack frame layout and instruction scheduling
// differ; the state machine, the calls and the values stored are identical.
s32 XmlDocument::parseXmlDeclare_(ReadStream* stream, Heap* heap)
{
    s32 result = -1;
    u32 pos = 0;
    u32 next = 0;
    s32 state = 0;
    s32 counter = 3;

    u8 c = 0;
    if (stream->readMemBlock(&c, 1) == 0)
        return -1;

    while (true)
    {
        next = pos + 1;

        switch (state)
        {
        case 0:
            // Scan for the start of a markup tag.
            state = (c == '<') ? 1 : 0;
            break;

        case 1:
            if (c == '!')
            {
                state = 2;
            }
            else if (c == '?')
            {
                // Skip the XML declaration, `<?xml ... ?>`.
                counter = 0;
                u8 ch;
                do
                {
                    if (stream->readMemBlock(&ch, 1) == 0)
                        return result;
                    --counter;
                } while (ch != '?');

                if (counter == 0)
                    return result;
                if (stream->readU8() != '>')
                    return result;

                state = 0;
                next = (pos + 2) - static_cast<u32>(counter);
                counter = 3;
            }
            else
            {
                // Reached the root element.
                result = static_cast<s32>(pos) - 1;
                return result;
            }
            break;

        case 2:
            if (c == '-')
            {
                if (stream->readU8() != '-')
                    return result;
                next = pos + 2;
                state = 3;
            }
            else if (c == 'D')
            {
                // Skip the DOCTYPE declaration and its internal subset.
                if (!readEqualString_(stream, "OCTYPE"))
                    return result;

                counter = 0;
                u8 ch;
                do
                {
                    if (stream->readMemBlock(&ch, 1) == 0)
                        return result;
                    --counter;
                } while (ch != '[');

                if (counter == 0)
                    return result;

                next = (pos + 7) - static_cast<u32>(counter);
                state = 0;
                counter = 3;
            }
            else if (c == 'E')
            {
                // Parse an ENTITY declaration.
                if (!readEqualString_(stream, "NTITY "))
                    return result;

                FixedSafeString<8> name;
                char* const name_buffer = name.getBuffer();
                const u32 name_size = static_cast<u32>(name.getBufferSize());
                if (static_cast<s32>(name_size) < 1)
                    return result;

                u32 i = 0;
                while (true)
                {
                    const u8 ch = stream->readU8();
                    name_buffer[i] = static_cast<char>(ch);
                    if (ch == ' ')
                        break;
                    ++i;
                    if (i >= name_size)
                        return result;
                }
                name_buffer[i] = SafeString::cNullChar;
                const u32 name_length = static_cast<u32>(name.calcLength());

                u8 quote = 0;
                if (stream->readMemBlock(&quote, 1) == 0)
                    return result;
                if (quote != '\'' && quote != '"')
                    return result;

                FixedSafeString<128> value;
                char* const value_buffer = value.getBuffer();
                const u32 value_size = static_cast<u32>(value.getBufferSize());
                if (static_cast<s32>(value_size) < 1)
                    return result;

                u32 j = 0;
                while (true)
                {
                    const u8 ch = stream->readU8();
                    value_buffer[j] = static_cast<char>(ch);
                    if (ch == quote)
                        break;
                    ++j;
                    if (j >= value_size)
                        return result;
                }
                value_buffer[j] = SafeString::cNullChar;
                const u32 value_length = static_cast<u32>(value.calcLength());

                if (!replaceXmlNumericCharacterReference_(value_buffer, value_size, 0))
                    return result;
                if (!replaceXmlCharacterEntityReference_(value_buffer, value_size, 0))
                    return result;

                next = pos + name_length;

                expandEntityList(mEntityList.size() + 1, heap);
                Entity* entity = mEntityList.emplaceBack();
                entity->mName.copy(name);
                entity->mValue.copy(value);

                next = next + value_length + 9;
                state = 0;
                counter = 3;
            }
            else
            {
                state = 2;
            }
            break;

        case 3:
            state = (c == '-') ? 4 : 3;
            break;

        case 4:
            if (c == '-')
            {
                if (stream->readMemBlock(&c, 1) == 0)
                    return result;
                if (c != '>')
                    return result;
                state = 0;
                next = pos + 2;
            }
            else
            {
                state = 3;
            }
            break;
        }

        if (stream->readMemBlock(&c, 1) == 0)
            return result;
        pos = next;
    }
}

// NON_MATCHING: codegen only: the stores that initialise the inlined constructor's members are
// scheduled in a different order; the logic is identical.
XmlDocument* XmlDocument::create(ReadStream* stream, Heap* heap, bool flag, u32 version)
{
    if (!heap)
        heap = HeapMgr::instance()->getCurrentHeap();

    XmlDocument* document = new (heap, 8) XmlDocument;
    document->mVersion = version;

    if (stream)
    {
        document->parseXml_(stream, heap, flag);
        if (!document->mRootElement)
        {
            delete document;
            return nullptr;
        }
    }
    else
    {
        document->mRootElement = new (heap, 8) XmlElement;
        document->resetEntity_(heap);
    }

    document->mHeap = heap;
    return document;
}

XmlElement* XmlDocument::findElement(const SafeString& path)
{
    if (!mRootElement)
        return nullptr;

    return mRootElement->findElementByAbsolutePath_(path);
}

// NON_MATCHING: codegen only: the loop-continuation block is laid out differently and register
// allocation differs; the checks, stores and input advances are otherwise identical.
bool XmlDocument::replaceXmlNumericCharacterReference_(char* str, u32 size, u32 offset)
{
    char* const work = reinterpret_cast<char*>(mNameBuffer);
    char* const out = reinterpret_cast<char*>(mElementStack);

    u32 length;
    if (str[0] == SafeString::cNullChar)
    {
        work[0] = SafeString::cNullChar;
        length = 0;
    }
    else
    {
        length = 0;
        do
        {
            work[length] = str[length];
            ++length;
        } while (str[length] != SafeString::cNullChar);
        work[length] = SafeString::cNullChar;

        if (length > size)
            return false;
    }

    u32 out_length = 0;
    if (size != 0 && length != 0)
    {
        u32 i = 0;
        while (true)
        {
            u32 base = i;

            if (i >= offset && i <= length - 4 && str[i] == '&')
            {
                if (i + 1 >= size)
                    break;

                if (str[i + 1] != '#')
                {
                    out[out_length++] = '&';
                }
                else if (i + 2 >= size)
                {
                    break;
                }
                else if (str[i + 2] == 'x')
                {
                    if (i + 5 >= size)
                        break;

                    if (str[i + 5] == ';')
                    {
                        const u32 value =
                            hexCharToValue(str[i + 3]) * 16 + hexCharToValue(str[i + 4]);
                        out_length += writeUtf8(out + out_length, value);
                        base = i + 5;
                    }
                }
                else
                {
                    if (i + 4 >= size)
                        break;

                    if (str[i + 4] == ';')
                    {
                        const u32 value =
                            hexCharToValue(str[i + 2]) * 10 + hexCharToValue(str[i + 3]);
                        out_length += writeUtf8(out + out_length, value);
                        base = i + 4;
                    }
                }
            }
            else
            {
                out[out_length++] = str[i];
            }

            if (out_length >= size)
                break;

            i = base + 1;
            if (i >= length)
                break;
        }
    }

    if (out_length >= size)
        out_length = size - 1;

    out[out_length] = SafeString::cNullChar;
    std::memcpy(str, out, out_length + 1);
    return true;
}

// NON_MATCHING: codegen only: register allocation and the unrolled value-copy loop are laid out
// differently; the entity matching and input advances are otherwise identical.
bool XmlDocument::replaceXmlCharacterEntityReference_(char* str, u32 size, u32 offset)
{
    char* const work = reinterpret_cast<char*>(mNameBuffer);
    char* const out = reinterpret_cast<char*>(mElementStack);

    u32 length = 0;
    if (str[0] == SafeString::cNullChar)
    {
        work[0] = SafeString::cNullChar;
    }
    else
    {
        do
        {
            work[length] = str[length];
            ++length;
        } while (str[length] != SafeString::cNullChar);
        work[length] = SafeString::cNullChar;
    }

    u32 out_length = 0;
    if (length != 0 && size != 0)
    {
        u32 i = 0;
        while (true)
        {
            if (i >= offset && i <= length - 2 && str[i] == '&')
            {
                u32 name_length = 0;

                for (Entity& entity : mEntityList)
                {
                    name_length = static_cast<u32>(entity.mName.calcLength());
                    if (name_length > size - i - 1)
                        return false;

                    if (str[i + 1 + name_length] != ';')
                        continue;

                    if (name_length != 0)
                    {
                        const char* const name = entity.mName.cstr();
                        u32 j = 0;
                        while (name[j] == work[i + 1 + j])
                        {
                            ++j;
                            if (j >= name_length)
                                break;
                        }
                        if (j < name_length)
                        {
                            name_length = 0;
                            continue;
                        }
                    }

                    const u32 value_length = static_cast<u32>(entity.mValue.calcLength());
                    const char* const value = entity.mValue.cstr();
                    for (u32 k = 0; k < value_length; ++k)
                        out[out_length + k] = value[k];
                    out_length += value_length;

                    break;
                }

                i += name_length + 1;
            }
            else
            {
                out[out_length++] = str[i];
            }

            ++i;
            if (i >= length || out_length >= size)
                break;
        }
    }

    if (out_length >= size)
        out_length = size - 1;

    out[out_length] = SafeString::cNullChar;
    std::memcpy(str, out, out_length + 1);
    return true;
}

// XmlElement is not decompiled yet, so the attribute list's freeBuffer is instantiated explicitly
// to make sure the symbol is emitted.
template void ObjList<XmlElement::XmlAttribute>::freeBuffer();
}  // namespace sead
