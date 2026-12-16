#include "prim/seadXmlDocument.h"

#include "Game/seadXmlElement.h"
#include "heap/seadHeap.h"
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

// XmlElement is not decompiled yet, so the attribute list's freeBuffer is instantiated explicitly
// to make sure the symbol is emitted.
template void ObjList<XmlElement::XmlAttribute>::freeBuffer();
}  // namespace sead
