#include <debug/seadDebugMenuPageBase.h>

#include <debug/seadDebugMenu.h>
#include <gfx/seadViewport.h>
#include <math/seadVector.h>

#include "KingSystem/Utils/seadDebugMenuItemBase.h"

namespace sead
{

DebugMenuPageBase::DebugMenuPageBase(s32 pageType, const SafeStringBase<char>& name)
    : mDebugMenu(nullptr), mPageType(pageType), mCurrentItemIndex(0), mOffset(0), mIsPaused(false),
      mCurrentItem(nullptr), mSkin(nullptr), mName(name)
{
}

DebugMenuPageBase::~DebugMenuPageBase()
{
    DebugMenu* menu = mDebugMenu;
    if (menu)
    {
        if (menu->mCurrentPage == this)
        {
            if (menu->mPageStack.size() >= 1)
                menu->mCurrentPage = menu->mPageStack.popBack();
            else
                menu->mCurrentPage = nullptr;
        }

        mDebugMenu = nullptr;

        menu->mPageList.erase(this);
        if (menu->mPageStack.isNodeLinked(this))
            menu->mPageStack.erase(this);
    }
}

// NON_MATCHING: the navigation logic is the same, but the compiler allocates registers differently
// and lays the basic blocks out in a different order.
s32 DebugMenuPageBase::calc()
{
    s32 itemSize = getItemSize_();
    if (itemSize <= mCurrentItemIndex)
    {
        mCurrentItemIndex = itemSize - 1;
        mOffset = updateOffset_(mCurrentItemIndex, getLineNum_(), 0);
    }

    DebugMenu* menu = mDebugMenu;
    s32 itemCount = getItemSize_();
    s32 lineNum = getLineNum_();

    const u32 trigRepeat =
        menu->mControllerWrapper.getTrigMask() | menu->mControllerWrapper.getRepeatMask();
    const u32 hold = menu->mControllerWrapper.getHoldMask();
    const u32 cHoldVertical = (1 << cPadIdx_Up) | (1 << cPadIdx_Down);
    const u32 cHoldHorizontal = (1 << cPadIdx_Left) | (1 << cPadIdx_Right);

    s32 result;

    if ((trigRepeat & (1 << cPadIdx_B)) != 0)
    {
        // Back: return to the previous page.
        if (menu->mPageStack.size() < 1)
        {
            result = 2;
        }
        else
        {
            menu->mCurrentPage = menu->mPageStack.popBack();
            result = 4;
        }
    }
    else if ((trigRepeat & (1 << cPadIdx_A)) != 0)
    {
        // Confirm the selected entry.
        if (mCurrentItemIndex < itemCount)
        {
            DebugMenuItemBase* item = getNthItem_(mCurrentItemIndex);
            if (item->mValue == -1)
            {
                result = 1;
            }
            else
            {
                for (auto it = menu->mPageList.begin(); it != menu->mPageList.end(); ++it)
                {
                    if (it->mPageType == item->mValue)
                    {
                        menu->changePage(&*it, true);
                        break;
                    }
                }
                result = 3;
            }
        }
        else
        {
            result = 0;
        }
    }
    else if ((hold & cHoldHorizontal) == 0)
    {
        if ((trigRepeat & (1 << cPadIdx_Up)) == 0)
        {
            if ((trigRepeat & (1 << cPadIdx_Down)) == 0)
            {
                result = 0;
            }
            else
            {
                // Down.
                DebugMenuItemBase* item = getNthItem_(mCurrentItemIndex);
                if (mIsPaused && item->mIsOpened)
                {
                    const s8 level = item->mLevel;
                    s32 skipped = 0;
                    DebugMenuItemBase* next = getNextItem_(item);
                    while (next && level < next->mLevel)
                    {
                        ++skipped;
                        next = getNextItem_(next);
                    }
                    mCurrentItemIndex += skipped;
                }

                ++mCurrentItemIndex;
                if (mCurrentItemIndex == itemCount)
                {
                    mCurrentItemIndex = 0;
                    mOffset = 0;
                    result = 10;
                }
                else
                {
                    mOffset = updateOffset_(mCurrentItemIndex, lineNum, mOffset);
                    result = 8;
                }
            }
        }
        else
        {
            // Up.
            const s32 previousIndex = mCurrentItemIndex;
            if (previousIndex == 0)
            {
                mOffset = updateOffset_(itemCount - 1, lineNum, 0);

                DebugMenuItemBase* item = getNthItem_(0);
                s32 found = -1;
                if (itemCount >= 1)
                {
                    s32 best = 0x7fffffff;
                    for (s32 i = 0; i < itemCount; ++i)
                    {
                        if (item->mLevel <= best)
                        {
                            found = i;
                            best = (mIsPaused && item->mIsOpened) ? item->mLevel : 0x7fffffff;
                        }
                        item = getNextItem_(item);
                    }
                }
                mCurrentItemIndex = found;
                result = 9;
            }
            else
            {
                mCurrentItemIndex = previousIndex - 1;

                DebugMenuItemBase* item = getNthItem_(0);
                s32 found = -1;
                if (previousIndex >= 1)
                {
                    s32 best = 0x7fffffff;
                    for (s32 i = 0; i < previousIndex; ++i)
                    {
                        if (item->mLevel <= best)
                        {
                            found = i;
                            best = (mIsPaused && item->mIsOpened) ? item->mLevel : 0x7fffffff;
                        }
                        item = getNextItem_(item);
                    }
                }
                mCurrentItemIndex = found;
                if (found < mOffset)
                    mOffset = found;
                result = 7;
            }
        }
    }
    else if ((hold & cHoldVertical) == 0)
    {
        if ((trigRepeat & (1 << cPadIdx_Left)) == 0)
        {
            if ((trigRepeat & (1 << cPadIdx_Right)) == 0)
            {
                result = 0;
            }
            else
            {
                // Right: collapse the selected folder.
                if (mIsPaused && mCurrentItemIndex < itemCount)
                {
                    DebugMenuItemBase* item = getNthItem_(mCurrentItemIndex);
                    item->mIsOpened = false;
                }
                result = 6;
            }
        }
        else
        {
            // Left: expand the selected folder, or move to its parent.
            if (!mIsPaused || mCurrentItemIndex >= itemCount)
            {
                result = 5;
            }
            else
            {
                DebugMenuItemBase* item = getNthItem_(mCurrentItemIndex);
                DebugMenuItemBase* next = getNextItem_(item);
                if ((!mIsPaused || !item->mIsOpened) && next && item->mLevel < next->mLevel)
                {
                    item->mIsOpened = true;
                }
                else
                {
                    DebugMenuItemBase* parent = getParentItem_(item);
                    if (parent)
                    {
                        parent->mIsOpened = true;
                        mCurrentItemIndex = getIndexOf_(parent);
                        if (mCurrentItemIndex < mOffset)
                            mOffset = mCurrentItemIndex;
                    }
                }
                mOffset = updateOffset_(mCurrentItemIndex, lineNum, mOffset);
                result = 5;
            }
        }
    }
    else
    {
        result = 0;
    }

    mCurrentItem = getNthItem_(mCurrentItemIndex);
    return result;
}

// NON_MATCHING: the same scroll offset is computed, but our build keeps the ring-buffer bookkeeping
// in callee-saved registers instead of stack slots and uses a different instruction selection for
// the wrap-around.
s32 DebugMenuPageBase::updateOffset_(s32 currentIndex, s32 lineNum, s32 offset)
{
    const s32 cLineNumMax = 0x80;

    if (lineNum >= getItemSize_())
        return offset;

    s32 lineToItem[cLineNumMax];

    s32 line = 0;
    s32 begin = 0;
    s32 itemIndex = 0;
    s32 itemCount = 0;

    DebugMenuItemBase* item = getNthItem_(0);
    if (item)
    {
        do
        {
            if (line >= lineNum && line != 0)
            {
                begin = (begin + 1 < cLineNumMax) ? begin + 1 : 0;
                --line;
            }
            if (line < cLineNumMax)
            {
                s32 lineIndex = begin + line;
                if (lineIndex >= cLineNumMax)
                    lineIndex -= cLineNumMax;
                lineToItem[lineIndex] = itemIndex;
                ++line;
            }

            if (itemIndex >= offset)
                ++itemCount;

            if (mIsPaused && item->mIsOpened)
            {
                const s8 level = item->mLevel;
                do
                {
                    ++itemIndex;
                    item = getNextItem_(item);
                    if (!item)
                        break;
                } while (level < item->mLevel);
            }
            else
            {
                item = getNextItem_(item);
                ++itemIndex;
            }
        } while ((itemIndex <= currentIndex || itemCount < lineNum) && item);
    }

    s32 index = begin;
    if (index >= cLineNumMax)
        index -= cLineNumMax;
    return lineToItem[index];
}

// NON_MATCHING: the same draw calls are made in the same order, but the compiler assigns the stack
// slots of the draw instance and the position/size locals differently and allocates registers
// differently.
void DebugMenuPageBase::draw(DrawContext* context)
{
    if (getItemSize_() == 0 || !mSkin)
        return;

    s32 itemSize = getItemSize_();
    s32 offset;
    if (itemSize > mCurrentItemIndex)
    {
        offset = mOffset;
    }
    else
    {
        mCurrentItemIndex = itemSize - 1;
        offset = updateOffset_(mCurrentItemIndex, getLineNum_(), 0);
        mOffset = offset;
    }

    const Viewport* viewport = mDebugMenu->mViewport;
    const f32 lineHeight = mSkin->getLineHeight();
    const f32 width = viewport->getSizeX();
    const f32 height = viewport->getSizeY();

    DebugMenuSkinBase::DrawInstance instance(context);

    mSkin->beginDrawImage(&instance, viewport);

    Vector3f pos(-width * 0.5f, height * 0.5f, 0.0f);
    Vector2f size(width, height);
    mSkin->drawBackground(&instance, pos, size);

    pos.x += 2.0f;
    pos.y -= 2.0f;
    size.x = width - 4.0f;
    size.y = lineHeight;
    mSkin->drawTitleBackground(&instance, pos, size);

    DebugMenuItemBase* item = getNthItem_(offset);
    drawItemsBackground_(&instance, item, pos.y - lineHeight);
    drawScrollBar_(&instance, item);
    mSkin->endDrawImage(&instance);
    mSkin->beginDrawText(&instance, viewport);

    pos.x = 4.0f - width * 0.5f;
    pos.y = height * 0.5f;
    mSkin->drawTitleText(&instance, pos, mName);

    pos.y -= lineHeight + 2.0f;
    drawItemsText_(&instance, item, pos.y);
    mSkin->endDrawText(&instance);
}

void DebugMenuPageBase::dump() {}

bool DebugMenuPageBase::setCurrentItemIndex(s32 index)
{
    s32 itemSize = getItemSize_();
    if (index < 0)
        return false;

    if (index >= itemSize)
        return false;

    mCurrentItemIndex = index;
    mCurrentItem = getNthItem_(index);

    if (mIsPaused)
    {
        DebugMenuItemBase* item = mCurrentItem;
        while ((item = getParentItem_(item)) != nullptr)
            item->mIsOpened = false;
    }

    s32 lineNum = getLineNum_();
    if (index < mOffset)
    {
        mOffset = index;
    }
    else if (index > mOffset)
    {
        mOffset = updateOffset_(index, lineNum, mOffset);
    }

    return true;
}

s32 DebugMenuPageBase::getLineNum_() const
{
    return static_cast<s32>(mDebugMenu->mViewport->getSizeY()) /
               static_cast<s32>(mSkin->getLineHeight()) -
           1;
}

}  // namespace sead
