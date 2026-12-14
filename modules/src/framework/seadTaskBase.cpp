#include <framework/seadTaskBase.h>

#include <framework/seadFramework.h>
#include <framework/seadMethodTree.h>
#include <framework/seadMethodTreeMgr.h>
#include <framework/seadTaskMgr.h>
#include <heap/seadHeapMgr.h>
#include <prim/seadScopedLock.h>

namespace sead
{
TaskBase::CreateArg::CreateArg() = default;

TaskBase::CreateArg::CreateArg(const TaskClassID& factory) : factory(factory) {}

TaskBase::MgrTaskArg::MgrTaskArg(const TaskClassID& classID) : CreateArg(classID)
{
    const s32 num = HeapMgr::getRootHeapNum();
    for (s32 i = 0; i < num; i++)
        heap_policies.mPolicies[i].adjust = true;

    for (s32 i = 0; i < num; i++)
        heap_policies.mPolicies[i].dont_create = i != 0;
}

TaskBase::SystemMgrTaskArg::SystemMgrTaskArg(const TaskClassID& classID) : MgrTaskArg(classID)
{
    tag = cSystem;
}

TaskBase::TaskBase(const TaskConstructArg& arg, const char* name)
    : TTreeNode<TaskBase*>(this), IDisposer(), INamable(), mParameter(arg.param),
      mTaskListNode(this), mHeapArray(*arg.heap_array), mTaskMgr(arg.mgr)
{
    mInternalFlag.makeAllZero();
    mTag = cApp;
    mState = cCreated;
    setName(name);
}

TaskBase::~TaskBase()
{
    if (mTaskMgr != nullptr)
    {
        while (child() != nullptr)
            mTaskMgr->destroyTaskSync(child()->value());
    }

    mState = cDead;
    detachAll();
    mTaskListNode.erase();
}

void TaskBase::attachCalcDraw()
{
    attachCalcImpl();
    attachDrawImpl();
}

void TaskBase::prepare() {}

void TaskBase::enterCommon()
{
    attachCalcImpl();
    attachDrawImpl();
    pauseCalc(false);
    pauseDraw(false);
    enter();
}

void TaskBase::enter() {}

void TaskBase::exit() {}

void TaskBase::onEvent(const TaskEvent&) {}

void TaskBase::adjustHeapWithSlackWithoutLock_(s32 index, u32 slack)
{
    Heap* heap = mHeapArray.getHeap(index);
    if (heap == nullptr || mHeapArray.mAdjusted[index])
        return;

    mHeapArray.mAdjusted[index] = true;

    void* ptr = nullptr;
    if (slack != 0)
        ptr = heap->tryAlloc(slack, 8);

    heap->adjust();

    if (ptr != nullptr)
        heap->free(ptr);
}

void TaskBase::adjustHeapAll()
{
    ScopedLock<CriticalSection> lock{&mTaskMgr->mCriticalSection};

    for (s32 i = 0; i < HeapMgr::getRootHeapNum(); i++)
        adjustHeapWithSlackWithoutLock_(i, 0);
}

void TaskBase::doneDestroy()
{
    mInternalFlag.set(4);
}

Framework* TaskBase::getFramework() const
{
    return mTaskMgr->mParentFramework;
}

MethodTreeMgr* TaskBase::getMethodTreeMgr() const
{
    return mTaskMgr->mParentFramework->mMethodTreeMgr;
}

void TaskBase::attachMethodWithCheck(s32 method_type, MethodTreeNode* node)
{
    getMethodTreeMgr()->attachMethod(method_type, node);
}

void TaskBase::pauseCalcChild(bool) {}

void TaskBase::pauseDrawChild(bool) {}
}  // namespace sead
