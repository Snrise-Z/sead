#pragma once

#include <basis/seadTypes.h>
#include <container/seadObjList.h>
#include <prim/seadSafeString.h>

namespace sead
{
class Heap;
class ReadStream;
class WriteStream;
class XmlElement;

class XmlDocument
{
public:
    XmlDocument()
        : mRootElement(nullptr), _10(nullptr), _18(nullptr), _20(nullptr), mVersion(0),
          mEntityList(), mHeap(nullptr)
    {
    }

    virtual ~XmlDocument();

    static XmlDocument* create(ReadStream* stream, Heap* heap, bool flag, u32 version);

    void save(WriteStream* stream, Heap* heap, bool flag, XmlElement* element) const;

    XmlElement* findElement(const SafeString& path) const;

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

    XmlElement* mRootElement;     // 0x08
    u8* _10;                      // 0x10
    u8* _18;                      // 0x18
    u8* _20;                      // 0x20
    u32 mVersion;                 // 0x28
    ObjList<Entity> mEntityList;  // 0x30
    Heap* mHeap;                  // 0x60
};

static_assert(sizeof(XmlDocument) == 0x68);
}  // namespace sead
