#pragma once

#include <basis/seadTypes.h>
#include <container/seadObjList.h>
#include <prim/seadSafeString.h>

#include "Game/seadXmlElement.h"

namespace sead
{
class Heap;
class ReadStream;
class WriteStream;

class XmlDocument
{
public:
    XmlDocument()
        : mRootElement(nullptr), mNameBuffer(nullptr), mElementStack(nullptr),
          mContentBuffer(nullptr), mVersion(0), mHeap(nullptr)
    {
    }

    virtual ~XmlDocument();

    static XmlDocument* create(ReadStream* stream, Heap* heap, bool flag, u32 version);

    bool save(WriteStream* stream, Heap* heap, bool flag, XmlElement* element) const;

    XmlElement* findElement(const SafeString& path);

    XmlElement* getRootElement() const { return mRootElement; }

private:
    struct Entity
    {
        FixedSafeString<8> mName;     // 0x00
        FixedSafeString<128> mValue;  // 0x20
    };

    void resetEntity_(Heap* heap);
    bool addEntity(const SafeString& name, const SafeString& value);
    void expandEntityList(s32 size, Heap* heap);

    void parseXml_(ReadStream* stream, Heap* heap, bool flag);
    s32 parseXmlDeclare_(ReadStream* stream, Heap* heap);
    XmlElement* parseXmlInstance_(ReadStream* stream, Heap* heap);

    static void writeXmlInstanceAsText_(WriteStream* stream, XmlElement* element, s32 depth,
                                        u32 version, Heap* heap);
    static void writeXmlContent_(WriteStream* stream, const XmlElement* element,
                                 XmlElement::ElementType type, u32 version, Heap* heap);
    static void writeXmlInstanceAsBinary_(WriteStream* stream, const XmlElement* element);
    static void parseXmlInstanceAsBinary_(XmlElement* element, ReadStream* stream, Heap* heap,
                                          BufferedSafeString* name, BufferedSafeString* value);
    static void writeXmlAttributes_(WriteStream* stream, const XmlElement* element);

    bool replaceXmlNumericCharacterReference_(char* str, u32 size, u32 offset);
    bool replaceXmlCharacterEntityReference_(char* str, u32 size, u32 offset);

    XmlElement* mRootElement;     // 0x08
    u8* mNameBuffer;              // 0x10
    u8* mElementStack;            // 0x18
    u8* mContentBuffer;           // 0x20
    u32 mVersion;                 // 0x28
    ObjList<Entity> mEntityList;  // 0x30
    Heap* mHeap;                  // 0x60
};

static_assert(sizeof(XmlDocument) == 0x68);
}  // namespace sead
