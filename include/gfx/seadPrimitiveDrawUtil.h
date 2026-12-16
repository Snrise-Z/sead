#ifndef SEAD_PRIMITIVE_DRAW_UTIL_H_
#define SEAD_PRIMITIVE_DRAW_UTIL_H_

#include <basis/seadTypes.h>

namespace sead
{
namespace PrimitiveDrawUtil
{
// Layout compatible with PrimitiveRendererUtil::Vertex (position, texture coordinate, color).
class Vertex;

void setQuadVertex(Vertex* vtx, u16* idx);
void setLineVertex(Vertex* vtx, u16* idx);
void setCubeVertex(Vertex* vtx, u16* idx);
void setWireCubeVertex(Vertex* vtx, u16* idx);
void setSphereVertex(Vertex* vtx, u16* idx, s32 x, s32 y);
void setDiskVertex(Vertex* vtx, u16* idx, s32 div);
void setCylinderVertex(Vertex* vtx, u16* idx, s32 div);

}  // namespace PrimitiveDrawUtil
}  // namespace sead

#endif  // SEAD_PRIMITIVE_DRAW_UTIL_H_
