#ifndef SEAD_PRIMITIVE_DRAW_MGR_NVN_H_
#define SEAD_PRIMITIVE_DRAW_MGR_NVN_H_

#include <gfx/seadColor.h>
#include <gfx/seadDrawContext.h>
#include <gfx/seadPrimitiveDrawMgrBase.h>
#include <gfx/seadTexture.h>
#include <heap/seadDisposer.h>
#include <heap/seadHeap.h>
#include <math/seadMatrix.h>
#include <math/seadVector.h>
#include <prim/seadSafeString.h>

namespace sead
{
class PrimitiveDrawMgrNvn : public PrimitiveDrawMgrBase
{
    SEAD_SINGLETON_DISPOSER(PrimitiveDrawMgrNvn)
public:
    PrimitiveDrawMgrNvn();
    virtual ~PrimitiveDrawMgrNvn() = default;

    void prepareFromBinaryImpl(Heap* heap, const void* bin_data, u32 bin_size) override;
    void prepareImpl(Heap* heap, const SafeString& path) override;
    void beginImpl(DrawContext* context, const Matrix34f& view_mtx,
                   const Matrix44f& proj_mtx) override;
    void endImpl(DrawContext* context) override;
    void drawQuadImpl(DrawContext* context, const Matrix34f& model_mtx, const Color4f& color0,
                      const Color4f& color1) override;
    void drawQuadImpl(DrawContext* context, const Matrix34f& model_mtx, const Texture& texture,
                      const Color4f& color0, const Color4f& color1, const Vector2f& uv0,
                      const Vector2f& uv1) override;
    void drawBoxImpl(DrawContext* context, const Matrix34f& model_mtx, const Color4f& color0,
                     const Color4f& color1) override;
    void drawCubeImpl(DrawContext* context, const Matrix34f& model_mtx, const Color4f& color0,
                      const Color4f& color1) override;
    void drawWireCubeImpl(DrawContext* context, const Matrix34f& model_mtx, const Color4f& color0,
                          const Color4f& color1) override;
    void drawLineImpl(DrawContext* context, const Matrix34f& model_mtx, const Color4f& color0,
                      const Color4f& color1) override;
    void drawSphere4x8Impl(DrawContext* context, const Matrix34f& model_mtx, const Color4f& color0,
                           const Color4f& color1) override;
    void drawSphere8x16Impl(DrawContext* context, const Matrix34f& model_mtx, const Color4f& color0,
                            const Color4f& color1) override;
    void drawDisk16Impl(DrawContext* context, const Matrix34f& model_mtx, const Color4f& color0,
                        const Color4f& color1) override;
    void drawDisk32Impl(DrawContext* context, const Matrix34f& model_mtx, const Color4f& color0,
                        const Color4f& color1) override;
    void drawCircle16Impl(DrawContext* context, const Matrix34f& model_mtx,
                          const Color4f& color) override;
    void drawCircle32Impl(DrawContext* context, const Matrix34f& model_mtx,
                          const Color4f& color) override;
    void drawCylinder16Impl(DrawContext* context, const Matrix34f& model_mtx, const Color4f& color0,
                            const Color4f& color1) override;
    void drawCylinder32Impl(DrawContext* context, const Matrix34f& model_mtx, const Color4f& color0,
                            const Color4f& color1) override;

private:
    u8 _28[0x7b0 - 0x28];
    void* mUniformBlockBuffer;   // 0x7b0
    u32 mUniformBlockIndex;      // 0x7b8
    u32 mPrevUniformBlockIndex;  // 0x7bc
    u32 mUniformBlockStride;     // 0x7c0
    u16 mField7c4;               // 0x7c4
};

}  // namespace sead

#endif  // SEAD_PRIMITIVE_DRAW_MGR_NVN_H_
