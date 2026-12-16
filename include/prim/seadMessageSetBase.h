#pragma once

#include <basis/seadTypes.h>

namespace sead
{
class Heap;

/// Library message set (LMS) functions, provided by the platform SDK.
extern "C" void* LMS_InitMessage(void* data);
extern "C" void LMS_CloseMessage(void* message);
extern "C" s32 LMS_GetTextNum(void* message);
extern "C" s32 LMS_GetTextSize(void* message, s32 index);
extern "C" s32 LMS_GetTextIndexByLabel(const void* message, const char* label);
extern "C" const char16_t* LMS_GetText(void* message, s32 index);
extern "C" void LMS_SetMemFuncs(void* (*alloc)(size_t), void (*free)(void*));

class MessageSetBase
{
public:
    virtual ~MessageSetBase();

    bool initialize(void* data, Heap* heap);
    void finalize();

    s32 calcTextSizeByIndex(s32 index) const;

    void* mMessage = nullptr;  // 0x08
    s32 mTextNum = 0;          // 0x10

private:
    static void* allocForLibms_(size_t size);
    static void freeForLibms_(void* ptr);

    static Heap* sHeapForLibms;
};
static_assert(sizeof(MessageSetBase) == 0x18);
}  // namespace sead
