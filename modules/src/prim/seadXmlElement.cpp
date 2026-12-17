#include <prim/seadXmlElement.h>

#include <basis/seadNew.h>
#include <heap/seadHeap.h>
#include <prim/seadMemUtil.h>

namespace sead
{
void XmlElement::setContent(u8* content, u32 size, bool owned)
{
    if (mContent != reinterpret_cast<const char*>(content))
    {
        if (mContent && mContentOwned)
            delete[] mContent;

        mContentOwned = owned;
        mContent = reinterpret_cast<const char*>(content);
        mContentSize = size;
    }
}

SafeString XmlElement::getContentString() const
{
    if (!mContent)
        return SafeString::cEmptyString;

    return SafeString(mContent);
}

void XmlElement::setContentString(const SafeString& content, Heap* heap)
{
    const s32 length = content.calcLength();
    char* buffer = new (heap, 8) char[length + 1];
    MemUtil::copy(buffer, content.cstr(), length);
    buffer[length] = '\0';
    setContent(reinterpret_cast<u8*>(buffer), length, true);
}

// NON_MATCHING: the working path's vtable pointer is cached in a callee-saved register and the
// current element is kept in memory instead of a register, which only shifts the stack slot and
// register allocation.
XmlElement* XmlElement::findElementByRelativePath_(const SafeString& path) const
{
    FixedSafeString<256> currentPath;
    currentPath = path;

    FixedSafeString<256> remainder;
    XmlElement* element = const_cast<XmlElement*>(this);

    while (true)
    {
        if (currentPath.comparen("..", 2) == 0)
        {
            element = element->getParent();
            if (!element)
                return nullptr;

            remainder = currentPath.getPart(2);
            currentPath = remainder.getPart(1);
            continue;
        }

        if (currentPath.isEmpty())
            return element;

        const XmlElement* found = element->getChild();
        if (!element->findSiblingElement_(&found, currentPath))
            return nullptr;

        element = const_cast<XmlElement*>(found);
        remainder = currentPath.getPart(element->mName.calcLength());
        if (remainder.isEmpty())
            return element;

        currentPath = remainder.getPart(1);
    }
}

// NON_MATCHING: the inlined string-length loop is expanded with a different pointer offset, but
// computes the same length.
bool XmlElement::findSiblingElement_(const XmlElement** element, SafeString path) const
{
    for (const XmlElement* node = *element; node; node = node->getNext())
    {
        const s32 nameLength = node->mName.calcLength();
        if (nameLength > 0 && node->mName.comparen(path, nameLength) == 0)
        {
            if (path.at(nameLength) == '/' || path.at(nameLength) == '\0')
            {
                *element = node;
                return true;
            }
        }
    }

    return false;
}
}  // namespace sead
