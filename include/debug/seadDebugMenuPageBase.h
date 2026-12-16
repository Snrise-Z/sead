#pragma once

#include <container/seadListImpl.h>
#include <debug/seadDebugMenuSkinBase.h>
#include <heap/seadDisposer.h>
#include <prim/seadRuntimeTypeInfo.h>
#include <prim/seadSafeString.h>

namespace sead
{
class DebugMenu;
class DebugMenuItemBase;
class DrawContext;

/// Base class of the debug menu's pages. It handles the navigation commands the debug menu feeds
/// it; the entries themselves are owned by the derived DebugMenuPage<T>.
class DebugMenuPageBase : public IDisposer
{
    SEAD_RTTI_BASE(DebugMenuPageBase)

public:
    DebugMenuPageBase(s32 pageType, const SafeStringBase<char>& name);
    ~DebugMenuPageBase() override;

    /// Processes one frame of input and returns the menu command that the input maps to.
    virtual s32 calc();
    virtual void draw(DrawContext* context);
    virtual void dump();

    /// Pauses or resumes updates of this page.
    virtual void setPause(bool pause);

    /// Number of entries on this page.
    virtual s32 getItemSize_() const = 0;

    /// Entry at the given index, or null if the index is out of range.
    virtual DebugMenuItemBase* getNthItem_(s32 index) = 0;

    /// Index of the given entry, or -1 if it is not on this page.
    virtual s32 getIndexOf_(DebugMenuItemBase* item) = 0;

    /// Entry that follows the given entry, or null if it is the last one.
    virtual DebugMenuItemBase* getNextItem_(DebugMenuItemBase* item) = 0;

    /// Closest enclosing entry of the given entry, or null if there is none.
    virtual DebugMenuItemBase* getParentItem_(DebugMenuItemBase* item) = 0;

    /// Draws the backgrounds of the visible entries.
    virtual void drawItemsBackground_(DebugMenuSkinBase::DrawInstance* instance,
                                      DebugMenuItemBase* item, f32 y);

    /// Draws the labels of the visible entries.
    virtual void drawItemsText_(DebugMenuSkinBase::DrawInstance* instance, DebugMenuItemBase* item,
                                f32 y);

    /// Draws the scroll bar of the page.
    virtual void drawScrollBar_(DebugMenuSkinBase::DrawInstance* instance, DebugMenuItemBase* item);

    /// Number of entries that fit on the screen.
    virtual s32 getLineNum_() const;

    /// Makes the entry at `index` the selected one. Returns whether the index was in range.
    bool setCurrentItemIndex(s32 index);

protected:
    friend class DebugMenu;

    /// Logical pad bits used by the debug menu's pad configuration, in cPadConfig order. The
    /// physical controller buttons are mapped onto these bits by DebugMenu.
    enum PadIndex
    {
        cPadIdx_A,
        cPadIdx_B,
        cPadIdx_Up,
        cPadIdx_Down,
        cPadIdx_Left,
        cPadIdx_Right,
    };

    /// Recomputes the scroll offset so that the entry at `currentIndex` is visible.
    s32 updateOffset_(s32 currentIndex, s32 lineNum, s32 offset);

    /// Node in the menu's list of pages.
    sead::ListNode mListNode;  // 0x20

    /// Node in the menu's navigation stack.
    sead::ListNode mActiveListNode;  // 0x30

    /// Menu this page belongs to; null while the page is not appended to a menu.
    DebugMenu* mDebugMenu;  // 0x40

    /// Identifier used by menu entries that open this page.
    s32 mPageType;  // 0x48

    /// Index of the selected entry.
    s32 mCurrentItemIndex;  // 0x4c

    /// Scroll offset of the first displayed entry.
    s32 mOffset;  // 0x50

    /// Whether input handling is paused.
    bool mIsPaused;  // 0x54

    /// Currently selected entry.
    DebugMenuItemBase* mCurrentItem;  // 0x58

    /// Skin that the page is drawn with.
    DebugMenuSkinBase* mSkin;  // 0x60

    /// Name of the page, shown as the title.
    FixedSafeString<128> mName;  // 0x68
};
static_assert(sizeof(DebugMenuPageBase) == 0x100, "sead::DebugMenuPageBase size mismatch");

}  // namespace sead
