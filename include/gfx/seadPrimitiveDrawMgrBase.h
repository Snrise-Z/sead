#ifndef SEAD_PRIMITIVE_DRAW_MGR_BASE_H_
#define SEAD_PRIMITIVE_DRAW_MGR_BASE_H_

#include <basis/seadTypes.h>
#include <gfx/seadColor.h>
#include <math/seadMatrix.h>
#include <math/seadVector.h>
#include <prim/seadSafeString.h>

namespace sead
{
class DrawContext;
class Heap;
class Texture;

class PrimitiveDrawMgrBase
{
public:
    virtual void prepareFromBinaryImpl(Heap* heap, const void* bin_data, u32 bin_size) = 0;
    virtual void prepareImpl(Heap* heap, const SafeString& path) = 0;
    virtual void beginImpl(DrawContext* context, const Matrix34f& view_mtx,
                           const Matrix44f& proj_mtx) = 0;
    virtual void endImpl(DrawContext* context) = 0;
    virtual void drawQuadImpl(DrawContext* context, const Matrix34f& model_mtx,
                              const Color4f& color0, const Color4f& color1) = 0;
    virtual void drawQuadImpl(DrawContext* context, const Matrix34f& model_mtx,
                              const Texture& texture, const Color4f& color0, const Color4f& color1,
                              const Vector2f& uv0, const Vector2f& uv1) = 0;
    virtual void drawBoxImpl(DrawContext* context, const Matrix34f& model_mtx,
                             const Color4f& color0, const Color4f& color1) = 0;
    virtual void drawCubeImpl(DrawContext* context, const Matrix34f& model_mtx,
                              const Color4f& color0, const Color4f& color1) = 0;
    virtual void drawWireCubeImpl(DrawContext* context, const Matrix34f& model_mtx,
                                  const Color4f& color0, const Color4f& color1) = 0;
    virtual void drawLineImpl(DrawContext* context, const Matrix34f& model_mtx,
                              const Color4f& color0, const Color4f& color1) = 0;
    virtual void drawSphere4x8Impl(DrawContext* context, const Matrix34f& model_mtx,
                                   const Color4f& color0, const Color4f& color1) = 0;
    virtual void drawSphere8x16Impl(DrawContext* context, const Matrix34f& model_mtx,
                                    const Color4f& color0, const Color4f& color1) = 0;
    virtual void drawDisk16Impl(DrawContext* context, const Matrix34f& model_mtx,
                                const Color4f& color0, const Color4f& color1) = 0;
    virtual void drawDisk32Impl(DrawContext* context, const Matrix34f& model_mtx,
                                const Color4f& color0, const Color4f& color1) = 0;
    virtual void drawCircle16Impl(DrawContext* context, const Matrix34f& model_mtx,
                                  const Color4f& color) = 0;
    virtual void drawCircle32Impl(DrawContext* context, const Matrix34f& model_mtx,
                                  const Color4f& color) = 0;
    virtual void drawCylinder16Impl(DrawContext* context, const Matrix34f& model_mtx,
                                    const Color4f& color0, const Color4f& color1) = 0;
    virtual void drawCylinder32Impl(DrawContext* context, const Matrix34f& model_mtx,
                                    const Color4f& color0, const Color4f& color1) = 0;
};

}  // namespace sead

#endif  // SEAD_PRIMITIVE_DRAW_MGR_BASE_H_
