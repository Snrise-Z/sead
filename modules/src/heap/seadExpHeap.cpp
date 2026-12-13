#include <heap/seadExpHeap.h>

namespace sead
{
bool ExpHeap::isEmpty() const
{
    return this->mUseList.size() == 0;
}

bool ExpHeap::isFreeable() const
{
    return true;
}

bool ExpHeap::isResizable() const
{
    return true;
}

bool ExpHeap::isAdjustable() const
{
    return true;
}

// MemBlockList is sorted by the overlay arena, so make sure the specialization is emitted here as
// well.
template void ListImpl::mergeSortImpl_<MemBlock, int (*)(const MemBlock*, const MemBlock*)>(
    ListNode*, ListNode*, s32, s32, int (*const&)(const MemBlock*, const MemBlock*));
}  // namespace sead
