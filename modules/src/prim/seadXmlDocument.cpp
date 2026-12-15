#include "prim/seadXmlDocument.h"

#include "Game/seadXmlElement.h"
#include "heap/seadHeap.h"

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
}  // namespace sead
