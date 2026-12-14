#pragma once

#include <prim/seadRuntimeTypeInfo.h>

namespace sead
{
class TaskEvent
{
    SEAD_RTTI_BASE(TaskEvent)
public:
    explicit TaskEvent(s32 type) : mType(type) {}

    s32 mType;
};
}  // namespace sead
