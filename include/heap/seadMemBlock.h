#pragma once

#include "basis/seadTypes.h"
#include "container/seadListImpl.h"
#include "container/seadOffsetList.h"

namespace sead
{
class ExpHeap;

class MemBlock
{
public:
    /// Recovers the block that owns the memory returned to the user at @a ptr.
    static MemBlock* FindManageArea(void* ptr)
    {
        const uintptr_t link = reinterpret_cast<uintptr_t*>(ptr)[-1];
        if (link & 1)
            return reinterpret_cast<MemBlock*>(link - 1);

        return reinterpret_cast<MemBlock*>(reinterpret_cast<u8*>(ptr) - sizeof(MemBlock));
    }

    static u32 getOffset() { return offsetof(MemBlock, mListNode); }

protected:
    friend class ExpHeap;

    ListNode mListNode;
    u16 mHeapCheckTag;
    u16 mOffset;
    size_t mSize;
};

using MemBlockList = OffsetList<MemBlock>;
}  // namespace sead
