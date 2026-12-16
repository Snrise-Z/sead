#pragma once

#include <prim/seadSafeString.h>

namespace sead
{
class Heap;
class XmlElement;

class XmlUtil
{
public:
    /// Create an element that is inserted after element, as its next sibling.
    static XmlElement* createBackSiblingElement(XmlElement* element, Heap* heap);
    /// Create an element that is appended to the children of element.
    static XmlElement* createBackChildElement(XmlElement* element, Heap* heap);
    /// Create an element that is appended to the children of element, then set its name and
    /// content.
    static XmlElement* createBackChildAndSetupElement(XmlElement* element, const SafeString& name,
                                                      const SafeString& content, Heap* heap);
};
}  // namespace sead
