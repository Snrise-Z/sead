#pragma once

#include <gfx/seadDisplayBuffer.h>
#include <nvn/nvn.h>

namespace sead
{
class DisplayBufferNvn : public DisplayBuffer
{
    SEAD_RTTI_OVERRIDE(DisplayBufferNvn, DisplayBuffer)
public:
    DisplayBufferNvn();

    void initializeImpl_(Heap* heap) override;

    void presentTextureAndAcquireNext();
    void waitAcquireDone();
    void setPresentInterval(u8 interval);
    void setTripleBuffer(bool triple_buffer);
    void setWindowCrop(s32 x, s32 y, s32 w, s32 h);
    void getWindowCrop(s32* x, s32* y, s32* w, s32* h) const;
    void applyChangeWindowCrop();

    NVNtexture* getTexture() const
    {
        return mTextures[static_cast<u32>(mTextureIndex) < 3 ? mTextureIndex : 0];
    }

private:
    NVNwindow* mWindow;              // 0x10
    NVNsync* mTextureAvailableSync;  // 0x18
    s32 mTextureIndex;               // 0x20
    NVNtexture* mTextures[3];        // 0x28
    NVNnativeWindow mNativeWindow;   // 0x40
    u8 mPresentInterval;             // 0x48
    u8 mTextureCount;                // 0x49
    bool mWindowCropDirty;           // 0x4a
    s32 mWindowCropX;                // 0x4c
    s32 mWindowCropY;                // 0x50
    s32 mWindowCropW;                // 0x54
    s32 mWindowCropH;                // 0x58
};

}  // namespace sead
