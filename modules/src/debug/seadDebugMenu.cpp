#include <debug/seadDebugMenu.h>

#include <controller/seadControllerMgr.h>
#include <devenv/seadFontMgr.h>
#include <gfx/seadTextWriter.h>

#include "KingSystem/Utils/seadDebugMenuPageBase.h"
#include "KingSystem/Utils/seadDebugMenuSkinDefault.h"

namespace sead
{

const u8 DebugMenu::cPadConfig[6] = {Controller::cPadIdx_A,    Controller::cPadIdx_B,
                                     Controller::cPadIdx_Up,   Controller::cPadIdx_Down,
                                     Controller::cPadIdx_Left, Controller::cPadIdx_Right};

DebugMenuSkinDefault DebugMenu::sDefaultSkin;

void DebugMenu::updateDefaultSkinMetrics_()
{
    if (sDefaultSkin.mLineHeight == 0.0f)
    {
        FontBase* font = TextWriter::getDefaultFont();
        if (font)
        {
            sDefaultSkin.mLineHeight = font->getHeight();
            sDefaultSkin.mFontWidth = font->getCharWidth('m');
        }
    }
}

DebugMenu::DebugMenu()
    : mCurrentPage(nullptr), mIsEnable(true), mIsPaused(false), mViewport(nullptr),
      mCurrentItemIndex(0), mSkin(&sDefaultSkin)
{
    mPageList.initOffset(offsetof(DebugMenuPageBase, mListNode));
    mPageStack.initOffset(offsetof(DebugMenuPageBase, mActiveListNode));

    if (ControllerMgr* mgr = ControllerMgr::instance())
    {
        if (mgr->getControllerNum() >= 1)
            mControllerWrapper.registerWith(mgr->getController(0), true);
    }

    mControllerWrapper.setPadConfig(6, cPadConfig, false);
    mControllerWrapper.setPadRepeat(3, 0, 0);
    mControllerWrapper.setPadRepeat(0x3c, 0x1e, 5);

    updateDefaultSkinMetrics_();
}

DebugMenu::~DebugMenu() = default;

void DebugMenu::calc()
{
    if (!mIsEnable || !mCurrentPage)
    {
        mCurrentItemIndex = 0;
        return;
    }

    updateDefaultSkinMetrics_();

    if (mCurrentPage->getItemSize_() != 0)
    {
        mCurrentItemIndex = mCurrentPage->calc();
        return;
    }

    if (mPageStack.isEmpty())
        return;

    mCurrentPage = mPageStack.popBack();
    mCurrentItemIndex = mCurrentPage->calc();
}

void DebugMenu::draw(DrawContext* context)
{
    if (!mIsEnable || !mCurrentPage)
        return;

    updateDefaultSkinMetrics_();

    mCurrentPage->draw(context);
}

void DebugMenu::appendPage(DebugMenuPageBase* page)
{
    mPageList.pushBack(page);
    page->mDebugMenu = this;
    page->mSkin = mSkin;
}

// NON_MATCHING: the node offset of the navigation stack is sign-extended into a separate register
// in the original and reused, while our build folds the sign extension into each pointer add and
// schedules it differently. Only instruction selection and register allocation differ.
void DebugMenu::changePage(DebugMenuPageBase* page, bool enable)
{
    if (!page)
        return;

    if (mCurrentPage == page)
        return;

    if (mCurrentPage)
    {
        bool removed = false;
        for (auto it = mPageStack.robustBegin(); it != mPageStack.robustEnd(); ++it)
        {
            if (removed || &*it == page)
            {
                mPageStack.erase(&*it);
                removed = true;
            }
        }

        if (!removed && enable)
            mPageStack.pushBack(mCurrentPage);
    }

    mCurrentPage = page;
}

void DebugMenu::setEnable(bool enable)
{
    mIsEnable = enable;
    mControllerWrapper.setEnable(enable);
}

void DebugMenu::setViewport(const Viewport* viewport)
{
    mViewport = viewport;
}

}  // namespace sead
