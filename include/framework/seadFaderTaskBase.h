#pragma once

#include <framework/seadMethodTree.h>
#include <framework/seadTaskBase.h>

namespace sead
{
class FaderTaskBase : public TaskBase
{
public:
    FaderTaskBase(const TaskConstructArg& arg, const char* name);
    ~FaderTaskBase() override;

    void startAsCreate_(const TaskBase::CreateArg& arg);

    void pauseCalc(bool b) override;
    void pauseCalcRec(bool b) override;
    void pauseCalcChild(bool b) override;
    void attachCalcImpl() override;
    void detachCalcImpl() override;
    MethodTreeNode* getMethodTreeNode(s32 method_type) override;
    void enter() override;

    virtual void calc();
    virtual void draw();

protected:
    void onCreateDone_(TaskBase* task);
    void calcCore_();
    void doCalc_();

    // Layout reconstructed from the constructor. The FaderTaskBase functions are not decompiled
    // yet, so the unnamed regions keep the repo's offset convention.
    s32 _d0;                                           // 0xd0
    TaskBase* _d8;                                     // 0xd8
    TaskBase::CreateArg mTakeoverArg;                  // 0xe0
    TaskBase* _198;                                    // 0x198
    DelegateEvent<TaskBase*>::Slot mOnCreateDoneSlot;  // 0x1a0
    MethodTreeNode mCalcMethodTreeNode;                // 0x210
    MethodTreeNode mDrawMethodTreeNode;                // 0x2a8
    u32 _340;                                          // 0x340
    u32 _344;                                          // 0x344
    u32 _348;                                          // 0x348
    u32 _34c;                                          // 0x34c
    u32 _350;                                          // 0x350
    bool _354;                                         // 0x354
    u32 _358;                                          // 0x358
};

}  // namespace sead
