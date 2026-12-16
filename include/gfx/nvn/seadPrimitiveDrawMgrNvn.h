#ifndef SEAD_PRIMITIVE_DRAW_MGR_NVN_H_
#define SEAD_PRIMITIVE_DRAW_MGR_NVN_H_

#include <devenv/seadFontMgr.h>
#include <gfx/seadColor.h>
#include <gfx/seadDrawContext.h>
#include <gfx/seadPrimitiveDrawMgrBase.h>
#include <gfx/seadTexture.h>
#include <heap/seadDisposer.h>
#include <heap/seadHeap.h>
#include <math/seadMatrix.h>
#include <math/seadVector.h>
#include <prim/seadSafeString.h>
#include "nvn/nvn.h"

namespace sead
{
class PrimitiveDrawMgrNvn : public PrimitiveDrawMgrBase
{
    SEAD_SINGLETON_DISPOSER(PrimitiveDrawMgrNvn)
public:
    PrimitiveDrawMgrNvn();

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
    virtual ~PrimitiveDrawMgrNvn();

    void swapUniformBlockBuffer();

private:
    void createBuffer_(NVNbuffer* buffer, ptrdiff_t offset, size_t size);
    void drawImpl_(NVNcommandBuffer* command_buffer, NVNdrawPrimitive primitive,
                   const Matrix34f& model_mtx, const Color4f& color0, const Color4f& color1,
                   NVNbuffer* vertex_buffer, u32 vertex_num, NVNbuffer* index_buffer, u32 index_num,
                   const Texture* texture, const Vector2f* uv0, const Vector2f* uv1);

    NVNprogram mProgram;                   // 0x28
    NVNbuffer mShaderBuffer;               // 0xe8
    NVNmemoryPool mShaderPool;             // 0x118
    NVNvertexAttribState mAttribState[3];  // 0x218
    u8 _224[4];                            // 0x224
    NVNvertexStreamState mStreamState;     // 0x228
    NVNmemoryPool mPool;                   // 0x230

    // Quad, Box
    NVNbuffer mQuadVertexBuffer;  // 0x330
    NVNbuffer mQuadIndexBuffer;   // 0x360
    NVNbuffer mBoxIndexBuffer;    // 0x390

    // Line
    NVNbuffer mLineVertexBuffer;  // 0x3c0
    NVNbuffer mLineIndexBuffer;   // 0x3f0

    // Cube
    NVNbuffer mCubeVertexBuffer;  // 0x420
    NVNbuffer mCubeIndexBuffer;   // 0x450

    // WireCube
    NVNbuffer mWireCubeVertexBuffer;  // 0x480
    NVNbuffer mWireCubeIndexBuffer;   // 0x4b0

    // SphereS
    NVNbuffer mSphereSVertexBuffer;  // 0x4e0
    NVNbuffer mSphereSIndexBuffer;   // 0x510

    // SphereL
    NVNbuffer mSphereLVertexBuffer;  // 0x540
    NVNbuffer mSphereLIndexBuffer;   // 0x570

    // DiskS
    NVNbuffer mDiskSVertexBuffer;  // 0x5a0
    NVNbuffer mDiskSIndexBuffer;   // 0x5d0

    // DiskL
    NVNbuffer mDiskLVertexBuffer;  // 0x600
    NVNbuffer mDiskLIndexBuffer;   // 0x630

    // CircleS, CircleL
    NVNbuffer mCircleSIndexBuffer;  // 0x660
    NVNbuffer mCircleLIndexBuffer;  // 0x690

    // CylinderS
    NVNbuffer mCylinderSVertexBuffer;  // 0x6c0
    NVNbuffer mCylinderSIndexBuffer;   // 0x6f0

    // CylinderL
    NVNbuffer mCylinderLVertexBuffer;  // 0x720
    NVNbuffer mCylinderLIndexBuffer;   // 0x750

    NVNbuffer mUniformBuffer;          // 0x780
    void* mUniformBlockMap;            // 0x7b0
    UniformBlockBuffer mUniformBlock;  // 0x7b8
    u32 mUniformBufferSize;            // 0x7c0
    bool mUniformBlockFull;            // 0x7c4
    bool mTextureEnabled;              // 0x7c5
};

}  // namespace sead

#endif  // SEAD_PRIMITIVE_DRAW_MGR_NVN_H_
