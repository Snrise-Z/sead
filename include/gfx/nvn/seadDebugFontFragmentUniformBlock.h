#pragma once

#include <gfx/seadColor.h>
#include "nvn/nvn.h"

namespace sead
{
// Fragment uniform block bound while drawing debug font text.
struct DebugFontFragmentUniformBlock
{
    Color4f color;                   // 0x00
    NVNtextureHandle textureHandle;  // 0x10
};
static_assert(sizeof(DebugFontFragmentUniformBlock) == 0x18);
}  // namespace sead
