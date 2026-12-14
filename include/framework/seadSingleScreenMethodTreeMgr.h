#ifndef SEAD_SINGLESCREENMETHODTREEMGR_H_
#define SEAD_SINGLESCREENMETHODTREEMGR_H_

#include <framework/seadMethodTree.h>
#include <framework/seadMethodTreeMgr.h>

namespace sead
{
/// Method tree manager that owns the method tree nodes for the root/sys/app calc and draw
/// trees of a single-screen framework.
class SingleScreenMethodTreeMgr : public MethodTreeMgr
{
    SEAD_RTTI_OVERRIDE(SingleScreenMethodTreeMgr, MethodTreeMgr)

public:
    SingleScreenMethodTreeMgr();
    ~SingleScreenMethodTreeMgr() override;

    void attachMethod(s32 type, MethodTreeNode* node) override;
    MethodTreeNode* getRootMethodTreeNode(s32 type) override;
    void pauseAll(bool paused) override;
    void pauseAppCalc(bool paused) override;

    void calc();
    void draw();

private:
    MethodTreeNode mRootCalc{&mCS};      // 0x48
    MethodTreeNode mSysCalc{&mCS};       // 0xe0
    MethodTreeNode mAppCalc{&mCS};       // 0x178
    MethodTreeNode mRootDraw{&mCS};      // 0x210
    MethodTreeNode mSysDraw{&mCS};       // 0x2a8
    MethodTreeNode mAppDraw{&mCS};       // 0x340
    MethodTreeNode mAppDrawFinal{&mCS};  // 0x3d8
};
static_assert(sizeof(SingleScreenMethodTreeMgr) == 0x470,
              "sead::SingleScreenMethodTreeMgr size mismatch");

}  // namespace sead

#endif  // SEAD_SINGLESCREENMETHODTREEMGR_H_
