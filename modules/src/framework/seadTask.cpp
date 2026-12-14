#include <framework/seadTask.h>

#include <framework/seadMethodTree.h>
#include <framework/seadMethodTreeMgr.h>
#include <prim/seadScopedLock.h>

namespace sead
{
// NON_MATCHING: the code inlined for the two MethodTreeNode members is scheduled in a different
// order and assigned different registers; the logic is identical.
Task::Task(const TaskConstructArg& arg, const char* name) : TaskBase(arg, name)
{
    mCalcNode.bind(Delegate<Task>(this, &Task::calc), name);
    mDrawNode.bind(Delegate<Task>(this, &Task::draw), name);
}

Task::~Task() = default;

const RuntimeTypeInfo::Interface* Task::getCorrespondingMethodTreeMgrTypeInfo() const
{
    return MethodTreeMgr::getRuntimeTypeInfoStatic();
}

void Task::attachCalcImpl()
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

void Task::attachDrawImpl()
{
    MethodTreeMgr* mgr = getMethodTreeMgr();
    ScopedLock<CriticalSection> lock(&mgr->mCS);

    auto* parent_node = parent();
    TaskBase* parent_task = parent_node ? parent_node->value() : nullptr;

    if (mTag != cSystem)
    {
        if (parent_task)
            parent_task->getMethodTreeNode(3)->pushFrontChild(&mDrawNode);
        else
            attachMethodWithCheck(3, &mDrawNode);
    }
    else
    {
        attachMethodWithCheck(2, &mDrawNode);
    }
}

void Task::detachCalcImpl()
{
    mCalcNode.detachAll();
}

void Task::detachDrawImpl()
{
    mDrawNode.detachAll();
}

void Task::pauseCalc(bool b)
{
    if (b)
        mCalcNode.setPauseFlag(MethodTreeNode::cPause_Self);
    else
        mCalcNode.setPauseFlag(MethodTreeNode::cPause_None);
}

void Task::pauseDraw(bool b)
{
    if (b)
        mDrawNode.setPauseFlag(MethodTreeNode::cPause_Self);
    else
        mDrawNode.setPauseFlag(MethodTreeNode::cPause_None);
}

void Task::pauseCalcRec(bool b)
{
    if (b)
        mCalcNode.setPauseFlag(MethodTreeNode::cPause_Both);
    else
        mCalcNode.setPauseFlag(MethodTreeNode::cPause_None);
}

void Task::pauseDrawRec(bool b)
{
    if (b)
        mDrawNode.setPauseFlag(MethodTreeNode::cPause_Both);
    else
        mDrawNode.setPauseFlag(MethodTreeNode::cPause_None);
}

void Task::pauseCalcChild(bool b)
{
    if (b)
        mCalcNode.setPauseFlag(MethodTreeNode::cPause_Child);
    else
        mCalcNode.setPauseFlag(MethodTreeNode::cPause_None);
}

void Task::pauseDrawChild(bool b)
{
    if (b)
        mDrawNode.setPauseFlag(MethodTreeNode::cPause_Child);
    else
        mDrawNode.setPauseFlag(MethodTreeNode::cPause_None);
}

// NON_MATCHING: the two conditional selects are scheduled differently; the logic is identical.
MethodTreeNode* Task::getMethodTreeNode(s32 method_type)
{
    MethodTreeNode* node = nullptr;
    if (u32(method_type) < 2)
        node = &mCalcNode;
    if (u32(method_type - 2) < 3)
        node = &mDrawNode;
    return node;
}
}  // namespace sead
