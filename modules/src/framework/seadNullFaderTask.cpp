#include <framework/seadNullFaderTask.h>

#include <framework/seadMethodTreeMgr.h>

namespace sead
{
NullFaderTask::NullFaderTask(const TaskConstructArg& arg) : FaderTaskBase(arg, "NullFaderTask")
{
    mFadeOutTime = 0;
    mFadeInStartTime = 0;
    mFadeInEndTime = 0;
}

void NullFaderTask::pauseDraw(bool) {}

void NullFaderTask::pauseDrawRec(bool) {}

void NullFaderTask::pauseDrawChild(bool) {}

void NullFaderTask::attachDrawImpl() {}

void NullFaderTask::detachDrawImpl() {}

MethodTreeNode* NullFaderTask::getMethodTreeNode(s32)
{
    return nullptr;
}

const RuntimeTypeInfo::Interface* NullFaderTask::getCorrespondingMethodTreeMgrTypeInfo() const
{
    return MethodTreeMgr::getRuntimeTypeInfoStatic();
}

void NullFaderTask::draw() {}
}  // namespace sead
