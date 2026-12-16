#include "prim/seadXmlUtil.h"

#include "Game/seadXmlElement.h"
#include "heap/seadHeap.h"

namespace sead
{
XmlElement* XmlUtil::createBackSiblingElement(XmlElement* element, Heap* heap)
{
    if (!heap)
        heap = element->mHeap;

    XmlElement* new_element = new (heap, 8) XmlElement;
    element->pushBackSibling(new_element);
    return new_element;
}

XmlElement* XmlUtil::createBackChildElement(XmlElement* element, Heap* heap)
{
    if (!heap)
        heap = element->mHeap;

    XmlElement* new_element = new (heap, 8) XmlElement;
    element->pushBackChild(new_element);
    return new_element;
}

XmlElement* XmlUtil::createBackChildAndSetupElement(XmlElement* element, const SafeString& name,
                                                    const SafeString& content, Heap* heap)
{
    if (!heap)
        heap = element->mHeap;

    XmlElement* new_element = new (heap, 8) XmlElement;
    element->pushBackChild(new_element);
    new_element->setName(name);

    if (content.isEmpty())
        new_element->setContent(nullptr, 0, false);
    else
        new_element->setContentString(content, heap);

    return new_element;
}
}  // namespace sead
