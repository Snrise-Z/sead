#pragma once

#include <framework/seadMethodTree.h>
#include <framework/seadTaskBase.h>

namespace sead
{
class FaderTaskBase : public TaskBase
{
public:
    // How the tasks involved in a fade are handled once the fade-out has finished.
    enum FadeType
    {
        cFadeType_None = 0,
        cFadeType_Takeover = 1,
        cFadeType_Swap = 2,
        cFadeType_Pause = 3,
        cFadeType_Destroy = 4,
        cFadeType_Invalid = 5,
    };

    // Progress of the fade, driven by calc()/calcCore_().
    enum Phase
    {
        cPhase_Idle = 0,
        cPhase_FadeOut = 1,
        cPhase_Hold = 2,
        cPhase_FadeIn = 3,
    };

    // Notification passed to onFadeEvent_() when a fade phase starts or ends.
    enum FadeEventType
    {
        cFadeEvent_StartFadeIn = 0,
        cFadeEvent_EndFadeIn = 1,
        cFadeEvent_StartFadeOut = 2,
        cFadeEvent_EndFadeOut = 3,
    };

    struct FadeEvent
    {
        FadeEventType mType;
    };

    FaderTaskBase(const TaskConstructArg& arg, const char* name);

    bool startAsCreate_(const TaskBase::CreateArg& arg);

    void pauseCalc(bool b) override;
    void pauseCalcRec(bool b) override;
    void pauseCalcChild(bool b) override;
    void attachCalcImpl() override;
    void detachCalcImpl() override;
    MethodTreeNode* getMethodTreeNode(s32 method_type) override;
    void enter() override;

    virtual void doCalc_();
    virtual void onFadeEvent_(const FadeEvent& event);
    virtual void calc();
    virtual void draw() = 0;

protected:
    void onCreateDone_(TaskBase* task);
    void calcCore_();

    FadeType mFadeType;                                // 0xd0
    TaskBase* mSrcTask;                                // 0xd8
    TaskBase::CreateArg mTakeoverArg;                  // 0xe0
    TaskBase* mCreatedTask;                            // 0x198
    DelegateEvent<TaskBase*>::Slot mOnCreateDoneSlot;  // 0x1a0
    MethodTreeNode mCalcMethodTreeNode;                // 0x210
    MethodTreeNode mCalcCoreMethodTreeNode;            // 0x2a8
    s32 mTimer;                                        // 0x340
    s32 mFadeOutTime;                                  // 0x344
    s32 mFadeInStartTime;                              // 0x348
    s32 mFadeInEndTime;                                // 0x34c
    f32 mFade;                                         // 0x350
    bool mCreatedTaskReady;                            // 0x354
    Phase mPhase;                                      // 0x358
};

}  // namespace sead
