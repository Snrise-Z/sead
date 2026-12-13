#include <heap/seadFrameHeap.h>

namespace sead
{
size_t FrameHeap::adjustBack_()
{
    size_t size = reinterpret_cast<uintptr_t>(mState.mHeadPtr) - getStartAddress();
    if (mParent->resizeBack(mStart, size))
    {
        mState.mTailPtr = mState.mHeadPtr;
        mSize = size;
    }
    else
    {
        size = mSize;
    }
    return size;
}
}  // namespace sead
