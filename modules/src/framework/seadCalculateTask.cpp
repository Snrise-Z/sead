#include "framework/seadCalculateTask.h"

#include "framework/seadMethodTreeMgr.h"
#include "prim/seadScopedLock.h"

namespace sead
{
CalculateTask::CalculateTask(const TaskConstructArg& arg) : TaskBase(arg)
{
    mCalcNode.bind(sead::Delegate<CalculateTask>{this, &CalculateTask::calc}, "CalculateTask");
}

CalculateTask::CalculateTask(const TaskConstructArg& arg, const char* name) : TaskBase(arg, name)
{
    mCalcNode.bind(sead::Delegate<CalculateTask>{this, &CalculateTask::calc}, name);
}

CalculateTask::~CalculateTask() = default;

void CalculateTask::pauseCalc(bool b)
{
    if (b)
        mCalcNode.setPauseFlag(MethodTreeNode::cPause_Self);
    else
        mCalcNode.setPauseFlag(MethodTreeNode::cPause_None);
}

void CalculateTask::pauseCalcRec(bool b)
{
    if (b)
        mCalcNode.setPauseFlag(MethodTreeNode::cPause_Both);
    else
        mCalcNode.setPauseFlag(MethodTreeNode::cPause_None);
}

void CalculateTask::pauseCalcChild(bool b)
{
    if (b)
        mCalcNode.setPauseFlag(MethodTreeNode::cPause_Child);
    else
        mCalcNode.setPauseFlag(MethodTreeNode::cPause_None);
}

void CalculateTask::pauseDraw(bool) {}

void CalculateTask::pauseDrawRec(bool) {}

void CalculateTask::pauseDrawChild(bool) {}

void CalculateTask::attachCalcImpl()
{
    MethodTreeMgr* mgr = getMethodTreeMgr();
    ScopedLock<CriticalSection> lock(&mgr->mCS);

    auto* parent_node = parent();
    TaskBase* parent_task = parent_node ? parent_node->value() : nullptr;

    if (mTag != cSystem)
    {
        if (parent_task)
            parent_task->getMethodTreeNode(1)->pushBackChild(&mCalcNode);
        else
            attachMethodWithCheck(1, &mCalcNode);
    }
    else
    {
        attachMethodWithCheck(0, &mCalcNode);
    }
}

void CalculateTask::attachDrawImpl() {}

void CalculateTask::detachCalcImpl()
{
    mCalcNode.detachAll();
}

void CalculateTask::detachDrawImpl() {}

const RuntimeTypeInfo::Interface* CalculateTask::getCorrespondingMethodTreeMgrTypeInfo() const
{
    return MethodTreeMgr::getRuntimeTypeInfoStatic();
}

MethodTreeNode* CalculateTask::getMethodTreeNode(s32 method_type)
{
    if (u32(method_type) < 2)
        return &mCalcNode;
    return nullptr;
}

void CalculateTask::calc() {}
}  // namespace sead
