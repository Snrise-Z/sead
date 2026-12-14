#pragma once

#include <framework/seadFaderTaskBase.h>

namespace sead
{
class NullFaderTask : public FaderTaskBase
{
public:
    NullFaderTask(const TaskConstructArg& arg);
    ~NullFaderTask() override;

    void pauseDraw(bool b) override;
    void pauseDrawRec(bool b) override;
    void pauseDrawChild(bool b) override;
    void attachDrawImpl() override;
    void detachDrawImpl() override;
    MethodTreeNode* getMethodTreeNode(s32 method_type) override;
    const RuntimeTypeInfo::Interface* getCorrespondingMethodTreeMgrTypeInfo() const override;
    void draw() override;
};

}  // namespace sead
