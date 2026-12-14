#include <framework/seadFaderTaskBase.h>

#include <framework/seadMethodTreeMgr.h>
#include <framework/seadTaskEvent.h>
#include <framework/seadTaskMgr.h>
#include <prim/seadScopedLock.h>
#include <thread/seadCriticalSection.h>

namespace sead
{
// NON_MATCHING: several member stores and the constants loaded for the two method tree nodes are
// scheduled in a different order and assigned different registers; the construction sequence is
// otherwise identical (all members are initialised and both delegates are bound as in the
// original).
FaderTaskBase::FaderTaskBase(const TaskConstructArg& arg, const char* name)
    : TaskBase(arg, name), mFadeType(cFadeType_Invalid), mSrcTask(nullptr), mCreatedTask(nullptr),
      mOnCreateDoneSlot(Delegate1<FaderTaskBase, TaskBase*>(this, &FaderTaskBase::onCreateDone_))
{
    mTimer = 0;
    mFadeOutTime = 30;
    mFadeInStartTime = 31;
    mFadeInEndTime = 61;
    mFade = 0.0f;
    mCreatedTaskReady = false;
    mPhase = cPhase_Idle;

    // The calc node is named up front, before the pause flag and delegate are set.
    mCalcMethodTreeNode.setName(name);
    mCalcMethodTreeNode.setPauseFlag(MethodTreeNode::cPause_Both);
    mCalcMethodTreeNode.bind(Delegate<FaderTaskBase>(this, &FaderTaskBase::calc), name);
    mCalcCoreMethodTreeNode.bind(Delegate<FaderTaskBase>(this, &FaderTaskBase::calcCore_),
                                 "calcCore_");
}

void FaderTaskBase::onCreateDone_(TaskBase* task)
{
    mCreatedTask = task;
    task->mInternalFlag.set(1);

    if (static_cast<u32>(mFadeType) < 4 && mFadeType != cFadeType_Swap)
        mCreatedTaskReady = true;
}

// NON_MATCHING: the phase dispatch tests the phases in a different order and the switch cases are
// laid out differently from the original, and some surrounding stores are scheduled in a different
// order; the logic is identical.
void FaderTaskBase::calcCore_()
{
    if (mPhase == cPhase_FadeIn)
    {
        if (mTimer <= mFadeInEndTime)
            return;

        onFadeEvent_(FadeEvent{cFadeEvent_EndFadeIn});
        mTimer = mFadeInEndTime + 1;
        mPhase = cPhase_Idle;

        detachCalcImpl();
        detachDrawImpl();

        if (mSrcTask != nullptr)
            mSrcTask->mInternalFlag.reset(1);
        if (mCreatedTask != nullptr)
            mCreatedTask->mInternalFlag.reset(1);
        return;
    }

    if (mPhase == cPhase_Hold)
    {
        if (mTimer <= mFadeInStartTime)
            return;

        mTimer = mFadeInStartTime + 1;
        if (!mCreatedTaskReady)
            return;

        if (mFadeType == cFadeType_Takeover)
            mCreatedTask->onEvent(TaskEvent(4));

        onFadeEvent_(FadeEvent{cFadeEvent_StartFadeIn});
        mPhase = cPhase_FadeIn;
        return;
    }

    if (mPhase != cPhase_FadeOut)
        return;

    if (mTimer <= mFadeOutTime)
        return;

    mTimer = mFadeOutTime + 1;
    if (!mTaskMgr->mCriticalSection.tryLock())
        return;

    onFadeEvent_(FadeEvent{cFadeEvent_EndFadeOut});
    mPhase = cPhase_Hold;

    switch (mFadeType)
    {
    case cFadeType_Takeover:
    {
        ScopedLock<CriticalSection> lock(&mTaskMgr->mCriticalSection);
        if (mFadeType == cFadeType_Takeover)
        {
            mTaskMgr->doDestroyTask_(mSrcTask);
            mSrcTask = nullptr;
        }
        mTaskMgr->doRequestCreateTask_(mTakeoverArg, &mOnCreateDoneSlot);
        break;
    }
    case cFadeType_Swap:
        mSrcTask->pauseCalc(true);
        mSrcTask->pauseDraw(true);
        mCreatedTask->pauseCalc(false);
        mCreatedTask->pauseDraw(false);
        mSrcTask->onEvent(TaskEvent(1));
        mCreatedTask->onEvent(TaskEvent(2));
        mCreatedTaskReady = true;
        break;
    case cFadeType_Pause:
        mSrcTask->pauseCalc(true);
        mSrcTask->pauseDraw(true);
        break;
    case cFadeType_Destroy:
    {
        TaskBase* task = mSrcTask->parent() ? mSrcTask->parent()->value() : nullptr;
        mTaskMgr->doDestroyTask_(mSrcTask);
        if (mCreatedTask != nullptr)
        {
            while (task != mCreatedTask)
            {
                mTaskMgr->doDestroyTask_(task);
                task = task->parent() ? task->parent()->value() : nullptr;
            }
        }
        task->pauseCalc(false);
        task->pauseDraw(false);
        task->onEvent(TaskEvent(0));
        mCreatedTaskReady = true;
        break;
    }
    default:
        break;
    }

    mTaskMgr->mCriticalSection.unlock();
}

void FaderTaskBase::enter()
{
    mPhase = cPhase_Idle;
    detachCalcImpl();
    detachDrawImpl();
}

// NON_MATCHING: the stores initialising the fade fields and the source task pointer are scheduled
// in a different order; the logic is identical.
bool FaderTaskBase::startAsCreate_(const TaskBase::CreateArg& arg)
{
    ScopedLock<CriticalSection> lock(&mTaskMgr->mCriticalSection);

    if (mPhase != cPhase_Idle)
        return false;

    mFadeType = cFadeType_None;
    mTakeoverArg = arg;

    bool created;
    {
        ScopedLock<CriticalSection> lock(&mTaskMgr->mCriticalSection);
        if (mFadeType == cFadeType_Takeover)
        {
            mTaskMgr->doDestroyTask_(mSrcTask);
            mSrcTask = nullptr;
        }
        created = mTaskMgr->doRequestCreateTask_(mTakeoverArg, &mOnCreateDoneSlot);
    }

    if (!created)
        return false;

    mPhase = cPhase_Hold;
    mCreatedTaskReady = false;
    mTimer = mFadeOutTime;
    mFade = 1.0f;
    mSrcTask = nullptr;
    attachCalcDraw();
    return true;
}

void FaderTaskBase::attachCalcImpl()
{
    mTaskMgr->mCalcDestructionTreeNode.pushBackChild(&mCalcCoreMethodTreeNode);
    attachMethodWithCheck(1, &mCalcMethodTreeNode);
    mCalcMethodTreeNode.setPauseFlag(MethodTreeNode::cPause_None);
}

void FaderTaskBase::pauseCalc(bool b)
{
    if (b)
        mCalcMethodTreeNode.setPauseFlag(MethodTreeNode::cPause_Self);
    else
        mCalcMethodTreeNode.setPauseFlag(MethodTreeNode::cPause_None);
}

void FaderTaskBase::pauseCalcRec(bool b)
{
    if (b)
        mCalcMethodTreeNode.setPauseFlag(MethodTreeNode::cPause_Both);
    else
        mCalcMethodTreeNode.setPauseFlag(MethodTreeNode::cPause_None);
}

void FaderTaskBase::pauseCalcChild(bool b)
{
    if (b)
        mCalcMethodTreeNode.setPauseFlag(MethodTreeNode::cPause_Child);
    else
        mCalcMethodTreeNode.setPauseFlag(MethodTreeNode::cPause_None);
}

void FaderTaskBase::calc()
{
    switch (mPhase)
    {
    case cPhase_FadeOut:
        if (mFadeOutTime < 1)
        {
            mFade = 0.0f;
        }
        else
        {
            mFade = static_cast<f32>(mTimer) / static_cast<f32>(mFadeOutTime + 1);
        }

        if (mTimer == 0)
            onFadeEvent_(FadeEvent{cFadeEvent_StartFadeOut});

        doCalc_();
        break;
    case cPhase_Hold:
        doCalc_();
        mFade = 1.0f;
        break;
    case cPhase_FadeIn:
        doCalc_();
        if (mFadeInEndTime - mFadeInStartTime != 0)
        {
            mFade = 1.0f - static_cast<f32>(mTimer - mFadeInStartTime) /
                               static_cast<f32>(mFadeInEndTime - mFadeInStartTime);
        }
        break;
    default:
        return;
    }

    mTimer++;
}

void FaderTaskBase::detachCalcImpl()
{
    mCalcMethodTreeNode.detachAll();
}

MethodTreeNode* FaderTaskBase::getMethodTreeNode(s32 method_type)
{
    if (u32(method_type) < 2)
        return &mCalcMethodTreeNode;
    return nullptr;
}

void FaderTaskBase::doCalc_() {}

void FaderTaskBase::onFadeEvent_(const FadeEvent&) {}
}  // namespace sead
