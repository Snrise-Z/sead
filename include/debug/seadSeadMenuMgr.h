#pragma once

#include <basis/seadTypes.h>

namespace sead
{
/// Manages the "SeadMenu" debug overlay.
class SeadMenuMgr
{
public:
    /// Sets the visible state of the two SeadMenu buttons.
    void setVisibleButtonMaybe(s32 button0, s32 button1);

private:
    // The manager's other fields have not been decompiled yet.
    u8 _0[0x210];  // 0x00
    // Screen-space rectangle set up by the game when the SeadMenu is initialised.
    f32 _210[4];    // 0x210
    u8 _220[0x18];  // 0x220

    u32 mVisibleButton0;  // 0x238
    u32 mVisibleButton1;  // 0x23c
};
}  // namespace sead
