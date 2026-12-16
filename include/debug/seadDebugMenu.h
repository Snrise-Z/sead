#pragma once

#include <basis/seadTypes.h>
#include <container/seadOffsetList.h>
#include <controller/seadControllerWrapper.h>

namespace sead
{
class DebugMenuPageBase;
class DebugMenuSkinBase;
class DebugMenuSkinDefault;
class DrawContext;
class Viewport;

/// A debug menu: a stack of pages that can be navigated with the controller.
class DebugMenu
{
public:
    DebugMenu();
    virtual ~DebugMenu();

    virtual void calc();
    virtual void draw(DrawContext* context);

    /// Registers `page` so that it can be made the current page.
    void appendPage(DebugMenuPageBase* page);

    /// Makes `page` the current page. If `enable` is set and `page` is not already on the
    /// navigation stack, the previous current page is pushed so that it can be returned to.
    void changePage(DebugMenuPageBase* page, bool enable);

    void setEnable(bool enable);
    void setViewport(const Viewport* viewport);

    /// Page that is currently displayed, or null if no page is shown.
    DebugMenuPageBase* getCurrentPage() const { return mCurrentPage; }

    /// Stack of pages that have been navigated into, most recently entered page last.
    const OffsetList<DebugMenuPageBase>& getPageStack() const { return mPageStack; }

    /// Index of the entry selected on the current page.
    s32 getCurrentItemIndex() const { return mCurrentItemIndex; }

private:
    friend class DebugMenuPageBase;

    static const u8 cPadConfig[6];
    static DebugMenuSkinDefault sDefaultSkin;

    static void updateDefaultSkinMetrics_();

    OffsetList<DebugMenuPageBase> mPageList;   // 0x08
    OffsetList<DebugMenuPageBase> mPageStack;  // 0x20
    DebugMenuPageBase* mCurrentPage;           // 0x38
    bool mIsEnable;                            // 0x40
    bool mIsPaused;                            // 0x41
    const Viewport* mViewport;                 // 0x48
    ControllerWrapper mControllerWrapper;      // 0x50
    s32 mCurrentItemIndex;                     // 0x208
    DebugMenuSkinBase* mSkin;                  // 0x210
    u8 _218[8];                                // 0x218
};
static_assert(sizeof(DebugMenu) == 0x220, "sead::DebugMenu size mismatch");

}  // namespace sead
