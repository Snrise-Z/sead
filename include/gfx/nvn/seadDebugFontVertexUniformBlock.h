#pragma once

#include <basis/seadTypes.h>
#include <math/seadMatrix.h>

namespace sead
{
// Vertex uniform block bound while drawing debug font text: the combined
// model-view-projection matrix followed by the indices of the glyphs to draw.
struct DebugFontVertexUniformBlock
{
    Matrix44f mtxMVP;       // 0x00
    u32 charIndices[0x80];  // 0x40
};
static_assert(sizeof(DebugFontVertexUniformBlock) == 0x240);
}  // namespace sead
