#pragma once

#include <basis/seadTypes.h>

namespace sead
{
class DebugMenu;

/// Manages the "SeadMenu" debug overlay.
class SeadMenuMgr
{
public:
    /// Sets the visible state of the two SeadMenu buttons.
    void setVisibleButtonMaybe(s32 button0, s32 button1);

    /// The debug menu managed by this manager.
    DebugMenu* getDebugMenu() const { return mDebugMenu; }

    /// Whether the debug menu is currently enabled.
    bool isDebugMenuEnabled() const { return mDebugMenuEnabled; }
    void setDebugMenuEnabled(bool enabled) { mDebugMenuEnabled = enabled; }

private:
    // The manager's other fields have not been decompiled yet.
    u8 _0[0x210];  // 0x00
    // Screen-space rectangle set up by the game when the SeadMenu is initialised.
    f32 _210[4];             // 0x210
    u8 _220[0x10];           // 0x220
    DebugMenu* mDebugMenu;   // 0x230
    u32 mVisibleButton0;     // 0x238
    u32 mVisibleButton1;     // 0x23c
    u8 _240[8];              // 0x240
    bool mDebugMenuEnabled;  // 0x248
};

/// Global SeadMenu manager instance, or null if no manager has been created.
extern SeadMenuMgr* sSeadMenuMgr;
}  // namespace sead
