#include <prim/seadMessageSetBase.h>

#include <basis/seadNew.h>

namespace sead
{
Heap* MessageSetBase::sHeapForLibms = nullptr;

MessageSetBase::~MessageSetBase() = default;

bool MessageSetBase::initialize(void* data, Heap* heap)
{
    sHeapForLibms = heap;
    LMS_SetMemFuncs(allocForLibms_, freeForLibms_);

    mMessage = LMS_InitMessage(data);
    const s32 text_num = LMS_GetTextNum(mMessage);
    if (text_num < 0)
    {
        LMS_CloseMessage(mMessage);
        mMessage = nullptr;
        mTextNum = 0;
    }
    else
    {
        mTextNum = text_num;
    }

    LMS_SetMemFuncs(nullptr, nullptr);
    sHeapForLibms = nullptr;
    return text_num >= 0;
}

void MessageSetBase::finalize()
{
    LMS_SetMemFuncs(nullptr, freeForLibms_);
    LMS_CloseMessage(mMessage);
    mMessage = nullptr;
    mTextNum = 0;
    LMS_SetMemFuncs(nullptr, nullptr);
}

s32 MessageSetBase::calcTextSizeByIndex(s32 index) const
{
    if (static_cast<u32>(mTextNum) <= static_cast<u32>(index))
        return 0;
    return LMS_GetTextSize(mMessage, index);
}

void* MessageSetBase::allocForLibms_(size_t size)
{
    return new (sHeapForLibms, 8) u8[size];
}

void MessageSetBase::freeForLibms_(void* ptr)
{
    if (ptr != nullptr)
        delete[] static_cast<u8*>(ptr);
}
}  // namespace sead
