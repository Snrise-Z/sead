#include <heap/seadSeparateHeap.h>

namespace sead
{
u64 SeparateHeap::getManagementAreaSize(u64 numBlocks)
{
    return sizeof(SeparateHeap) + numBlocks * sizeof(Block);
}
}  // namespace sead
