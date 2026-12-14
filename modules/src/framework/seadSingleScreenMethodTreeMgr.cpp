#include <framework/seadSingleScreenMethodTreeMgr.h>

namespace sead
{
// NON_MATCHING: the compiler orders the inlined member node construction and field stores
// differently (it builds each node's disposer before its tree node rather than after); the same
// nodes are constructed, named, linked and paused as in the original.
SingleScreenMethodTreeMgr::SingleScreenMethodTreeMgr()
    : mRootCalc(&mCS), mSysCalc(&mCS), mAppCalc(&mCS), mRootDraw(&mCS), mSysDraw(&mCS),
      mAppDraw(&mCS), mAppDrawFinal(&mCS)
{
    mRootCalc.setName("sead::RootCalc");
    mSysCalc.setName("sead::SysCalc");
    mAppCalc.setName("sead::AppCalc");
    mRootDraw.setName("sead::RootDraw");
    mSysDraw.setName("sead::SysDraw");
    mAppDraw.setName("sead::AppDraw");
    mAppDrawFinal.setName("sead::AppDrawFinal");

    mRootCalc.pushBackChild(&mSysCalc);
    mRootCalc.pushBackChild(&mAppCalc);
    mRootDraw.pushBackChild(&mAppDraw);
    mRootDraw.pushBackChild(&mAppDrawFinal);
    mRootDraw.pushBackChild(&mSysDraw);

    mSysCalc.setPauseFlag(MethodTreeNode::cPause_None);
    mSysDraw.setPauseFlag(MethodTreeNode::cPause_None);
    mAppCalc.setPauseFlag(MethodTreeNode::cPause_None);
    mAppDraw.setPauseFlag(MethodTreeNode::cPause_None);
    mAppDrawFinal.setPauseFlag(MethodTreeNode::cPause_None);
    mRootCalc.setPauseFlag(MethodTreeNode::cPause_Both);
    mRootDraw.setPauseFlag(MethodTreeNode::cPause_Both);
}

SingleScreenMethodTreeMgr::~SingleScreenMethodTreeMgr() = default;

void SingleScreenMethodTreeMgr::attachMethod(s32 type, MethodTreeNode* node)
{
    switch (type)
    {
    case 0:
        mSysCalc.pushBackChild(node);
        break;
    case 1:
        mAppCalc.pushBackChild(node);
        break;
    case 2:
        mSysDraw.pushFrontChild(node);
        break;
    case 3:
        mAppDraw.pushFrontChild(node);
        break;
    case 4:
        mAppDrawFinal.pushFrontChild(node);
        break;
    default:
        break;
    }
}

MethodTreeNode* SingleScreenMethodTreeMgr::getRootMethodTreeNode(s32 type)
{
    switch (type)
    {
    case 0:
        return &mSysCalc;
    case 1:
        return &mAppCalc;
    case 2:
        return &mSysDraw;
    case 3:
        return &mAppDraw;
    case 4:
        return &mAppDrawFinal;
    default:
        return nullptr;
    }
}

void SingleScreenMethodTreeMgr::pauseAll(bool paused)
{
    if (paused)
    {
        mRootCalc.setPauseFlag(MethodTreeNode::cPause_Both);
        mRootDraw.setPauseFlag(MethodTreeNode::cPause_Both);
    }
    else
    {
        mRootCalc.setPauseFlag(MethodTreeNode::cPause_None);
        mRootDraw.setPauseFlag(MethodTreeNode::cPause_None);
    }
}

void SingleScreenMethodTreeMgr::pauseAppCalc(bool paused)
{
    if (paused)
        mAppCalc.setPauseFlag(MethodTreeNode::cPause_Both);
    else
        mAppCalc.setPauseFlag(MethodTreeNode::cPause_None);
}

void SingleScreenMethodTreeMgr::calc()
{
    mRootCalc.call();
}

void SingleScreenMethodTreeMgr::draw()
{
    mRootDraw.call();
}

}  // namespace sead
