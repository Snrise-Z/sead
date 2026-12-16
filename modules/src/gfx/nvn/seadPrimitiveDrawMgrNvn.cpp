#include <gfx/nvn/seadPrimitiveDrawMgrNvn.h>

#include <basis/seadNew.h>
#include <filedevice/seadFileDeviceMgr.h>
#include <gfx/nin/seadGraphicsNvn.h>
#include <gfx/seadPrimitiveDrawUtil.h>
#include <gfx/seadPrimitiveRendererUtil.h>
#include "nvn/nvn.h"
#include "nvn/nvn_FuncPtrInline.h"

namespace sead
{
SEAD_SINGLETON_DISPOSER_IMPL(PrimitiveDrawMgrNvn)

PrimitiveDrawMgrNvn::~PrimitiveDrawMgrNvn() = default;

PrimitiveDrawMgrNvn::PrimitiveDrawMgrNvn()
    : mUniformBlockMap(nullptr), mUniformBufferSize(0x32000), mUniformBlockFull(false),
      mTextureEnabled(false)
{
}

void PrimitiveDrawMgrNvn::createBuffer_(NVNbuffer* buffer, ptrdiff_t offset, size_t size)
{
    NVNdevice* device = GraphicsNvn::instance()->getNvnDevice();

    NVNbufferBuilder bufferBuilder;
    nvnBufferBuilderSetDevice(&bufferBuilder, device);
    nvnBufferBuilderSetDefaults(&bufferBuilder);
    nvnBufferBuilderSetStorage(&bufferBuilder, &mPool, offset, size);
    nvnBufferInitialize(buffer, &bufferBuilder);
}

void PrimitiveDrawMgrNvn::swapUniformBlockBuffer()
{
    mUniformBlock.swap(mUniformBlock.getOffset(), mUniformBufferSize);
    mUniformBlockFull = false;
}

void PrimitiveDrawMgrNvn::prepareImpl(Heap* heap, const SafeString& path)
{
    FileDevice::LoadArg load_arg = {};
    load_arg.path = path;
    load_arg.heap = heap;
    load_arg.alignment = 0x1000;
    load_arg.buffer_size_alignment = 0x1000;

    void* bin_data = FileDeviceMgr::instance()->tryLoad(load_arg);
    prepareFromBinaryImpl(heap, bin_data, load_arg.read_size);
}

// NON_MATCHING: the inlined buffer creation helper is allocated differently: register assignment
// and instruction ordering of the NVN call sequences differ, and the constant stores that fill the
// circle index buffers are grouped differently. The same NVN calls, arguments and constants are
// emitted.
void PrimitiveDrawMgrNvn::prepareFromBinaryImpl(Heap* heap, const void* bin_data, u32 bin_size)
{
    struct ShaderBinaryHeader
    {
        u32 offset1;
        u32 offset2;
        u32 shaderDataOffset;
        u32 offset4;
    };

    // PrimitiveDrawUtil::Vertex is the NVN counterpart of PrimitiveRendererUtil::Vertex and has the
    // same layout, so the mapped vertex buffers are filled through the latter.
    constexpr size_t kVertexSize = sizeof(PrimitiveRendererUtil::Vertex);

    NVNdevice* device = GraphicsNvn::instance()->getNvnDevice();

    nvnProgramInitialize(&mProgram, device);

    NVNbufferBuilder bufferBuilder;

    // Shader code
    {
        NVNmemoryPoolBuilder poolBuilder;
        nvnMemoryPoolBuilderSetDefaults(&poolBuilder);
        nvnMemoryPoolBuilderSetDevice(&poolBuilder, device);
        nvnMemoryPoolBuilderSetFlags(&poolBuilder, NVN_MEMORY_POOL_FLAGS_CPU_UNCACHED |
                                                       NVN_MEMORY_POOL_FLAGS_GPU_CACHED |
                                                       NVN_MEMORY_POOL_FLAGS_SHADER_CODE);

        size_t paddedShaderSize = (size_t(bin_size) + 0xFFF) & ~size_t(0xFFF);

        nvnMemoryPoolBuilderSetStorage(&poolBuilder, const_cast<void*>(bin_data), paddedShaderSize);
        nvnMemoryPoolInitialize(&mShaderPool, &poolBuilder);

        nvnBufferBuilderSetDevice(&bufferBuilder, device);
        nvnBufferBuilderSetDefaults(&bufferBuilder);
        nvnBufferBuilderSetStorage(&bufferBuilder, &mShaderPool, 0, paddedShaderSize);
        nvnBufferInitialize(&mShaderBuffer, &bufferBuilder);
    }

    NVNbufferAddress shaderAddress = nvnBufferGetAddress(&mShaderBuffer);

    const ShaderBinaryHeader* header = static_cast<const ShaderBinaryHeader*>(bin_data);
    NVNshaderData shaderData[2]{
        {shaderAddress + header->shaderDataOffset,
         reinterpret_cast<void*>(uintptr_t(bin_data) + ptrdiff_t(header->offset1))},
        {shaderAddress + header->offset4,
         reinterpret_cast<void*>(uintptr_t(bin_data) + ptrdiff_t(header->offset2))}};
    nvnProgramSetShaders(&mProgram, sizeof(shaderData) / sizeof(NVNshaderData), shaderData);

    // Vertex layout
    nvnVertexAttribStateSetDefaults(&mAttribState[0]);
    nvnVertexAttribStateSetDefaults(&mAttribState[1]);
    nvnVertexAttribStateSetDefaults(&mAttribState[2]);
    nvnVertexAttribStateSetFormat(&mAttribState[0], NVN_FORMAT_RGB32F, 0);
    nvnVertexAttribStateSetFormat(&mAttribState[1], NVN_FORMAT_RG32F, 0xc);
    nvnVertexAttribStateSetFormat(&mAttribState[2], NVN_FORMAT_RGBA32F, 0x14);

    nvnVertexStreamStateSetDefaults(&mStreamState);
    nvnVertexStreamStateSetStride(&mStreamState, 0x24);

    // Vertex and index buffers of the primitives, followed by the uniform block buffer.
    // Each buffer is a sub-allocation of mPool, the offsets below are byte offsets into it.
    {
        size_t poolSize = (size_t(mUniformBufferSize + 0x4000) + 0xFFF) & ~size_t(0xFFF);

        NVNmemoryPoolBuilder poolBuilder;
        nvnMemoryPoolBuilderSetDefaults(&poolBuilder);
        nvnMemoryPoolBuilderSetDevice(&poolBuilder, device);
        nvnMemoryPoolBuilderSetFlags(&poolBuilder, NVN_MEMORY_POOL_FLAGS_CPU_UNCACHED |
                                                       NVN_MEMORY_POOL_FLAGS_GPU_CACHED);

        void* storage = new (heap, 0x1000) char[poolSize];
        nvnMemoryPoolBuilderSetStorage(&poolBuilder, storage, poolSize);
        nvnMemoryPoolInitialize(&mPool, &poolBuilder);
    }

    {
        // Quad
        createBuffer_(&mQuadVertexBuffer, 0, 4 * kVertexSize);
        createBuffer_(&mQuadIndexBuffer, 0x90, 6 * sizeof(u16));

        PrimitiveDrawUtil::Vertex* vtx =
            static_cast<PrimitiveDrawUtil::Vertex*>(nvnBufferMap(&mQuadVertexBuffer));
        u16* idx = static_cast<u16*>(nvnBufferMap(&mQuadIndexBuffer));
        PrimitiveDrawUtil::setQuadVertex(vtx, idx);
        PrimitiveRendererUtil::Vertex* quad = reinterpret_cast<PrimitiveRendererUtil::Vertex*>(vtx);
        quad[0].uv.x = 0.0f;
        quad[0].uv.y = 0.0f;
        quad[1].uv.x = 1.0f;
        quad[1].uv.y = 0.0f;
        quad[2].uv.x = 0.0f;
        quad[2].uv.y = 1.0f;
        quad[3].uv.x = 1.0f;
        quad[3].uv.y = 1.0f;
    }

    {
        // Box
        createBuffer_(&mBoxIndexBuffer, 0x9c, 4 * sizeof(u16));

        u16* idx = static_cast<u16*>(nvnBufferMap(&mBoxIndexBuffer));
        idx[0] = 0;
        idx[1] = 1;
        idx[2] = 3;
        idx[3] = 2;
    }

    {
        // Line
        createBuffer_(&mLineVertexBuffer, 0xa4, 2 * kVertexSize);
        createBuffer_(&mLineIndexBuffer, 0xec, 2 * sizeof(u16));

        PrimitiveDrawUtil::Vertex* vtx =
            static_cast<PrimitiveDrawUtil::Vertex*>(nvnBufferMap(&mLineVertexBuffer));
        u16* idx = static_cast<u16*>(nvnBufferMap(&mLineIndexBuffer));
        PrimitiveDrawUtil::setLineVertex(vtx, idx);
    }

    {
        // Cube
        createBuffer_(&mCubeVertexBuffer, 0xf0, 8 * kVertexSize);
        createBuffer_(&mCubeIndexBuffer, 0x210, 36 * sizeof(u16));

        PrimitiveDrawUtil::Vertex* vtx =
            static_cast<PrimitiveDrawUtil::Vertex*>(nvnBufferMap(&mCubeVertexBuffer));
        u16* idx = static_cast<u16*>(nvnBufferMap(&mCubeIndexBuffer));
        PrimitiveDrawUtil::setCubeVertex(vtx, idx);
    }

    {
        // WireCube
        createBuffer_(&mWireCubeVertexBuffer, 0x258, 8 * kVertexSize);
        createBuffer_(&mWireCubeIndexBuffer, 0x378, 17 * sizeof(u16));

        PrimitiveDrawUtil::Vertex* vtx =
            static_cast<PrimitiveDrawUtil::Vertex*>(nvnBufferMap(&mWireCubeVertexBuffer));
        u16* idx = static_cast<u16*>(nvnBufferMap(&mWireCubeIndexBuffer));
        PrimitiveDrawUtil::setWireCubeVertex(vtx, idx);
    }

    {
        // SphereS
        createBuffer_(&mSphereSVertexBuffer, 0x39c, (4 * 8 + 2) * kVertexSize);
        createBuffer_(&mSphereSIndexBuffer, 0x864, (4 * 8 * 6) * sizeof(u16));

        PrimitiveDrawUtil::Vertex* vtx =
            static_cast<PrimitiveDrawUtil::Vertex*>(nvnBufferMap(&mSphereSVertexBuffer));
        u16* idx = static_cast<u16*>(nvnBufferMap(&mSphereSIndexBuffer));
        PrimitiveDrawUtil::setSphereVertex(vtx, idx, 8, 4);
    }

    {
        // SphereL
        createBuffer_(&mSphereLVertexBuffer, 0x9e4, (8 * 16 + 2) * kVertexSize);
        createBuffer_(&mSphereLIndexBuffer, 0x1c2c, (8 * 16 * 6) * sizeof(u16));

        PrimitiveDrawUtil::Vertex* vtx =
            static_cast<PrimitiveDrawUtil::Vertex*>(nvnBufferMap(&mSphereLVertexBuffer));
        u16* idx = static_cast<u16*>(nvnBufferMap(&mSphereLIndexBuffer));
        PrimitiveDrawUtil::setSphereVertex(vtx, idx, 16, 8);
    }

    {
        // DiskS
        createBuffer_(&mDiskSVertexBuffer, 0x222c, (16 + 1) * kVertexSize);
        createBuffer_(&mDiskSIndexBuffer, 0x2490, (8 * 6) * sizeof(u16));

        PrimitiveDrawUtil::Vertex* vtx =
            static_cast<PrimitiveDrawUtil::Vertex*>(nvnBufferMap(&mDiskSVertexBuffer));
        u16* idx = static_cast<u16*>(nvnBufferMap(&mDiskSIndexBuffer));
        PrimitiveDrawUtil::setDiskVertex(vtx, idx, 16);
    }

    {
        // DiskL
        createBuffer_(&mDiskLVertexBuffer, 0x24f0, (32 + 1) * kVertexSize);
        createBuffer_(&mDiskLIndexBuffer, 0x2994, (16 * 6) * sizeof(u16));

        PrimitiveDrawUtil::Vertex* vtx =
            static_cast<PrimitiveDrawUtil::Vertex*>(nvnBufferMap(&mDiskLVertexBuffer));
        u16* idx = static_cast<u16*>(nvnBufferMap(&mDiskLIndexBuffer));
        PrimitiveDrawUtil::setDiskVertex(vtx, idx, 32);
    }

    {
        // CircleS
        createBuffer_(&mCircleSIndexBuffer, 0x2a54, 16 * sizeof(u16));

        u16* idx = static_cast<u16*>(nvnBufferMap(&mCircleSIndexBuffer));
        for (s32 i = 0; i < 16; i++)
            idx[i] = i;
    }

    {
        // CircleL
        createBuffer_(&mCircleLIndexBuffer, 0x2a74, 32 * sizeof(u16));

        u16* idx = static_cast<u16*>(nvnBufferMap(&mCircleLIndexBuffer));
        for (s32 i = 0; i < 32; i++)
            idx[i] = i;
    }

    {
        // CylinderS
        createBuffer_(&mCylinderSVertexBuffer, 0x2ab4, (16 * 2 + 2) * kVertexSize);
        createBuffer_(&mCylinderSIndexBuffer, 0x2f7c, (16 * 12) * sizeof(u16));

        PrimitiveDrawUtil::Vertex* vtx =
            static_cast<PrimitiveDrawUtil::Vertex*>(nvnBufferMap(&mCylinderSVertexBuffer));
        u16* idx = static_cast<u16*>(nvnBufferMap(&mCylinderSIndexBuffer));
        PrimitiveDrawUtil::setCylinderVertex(vtx, idx, 16);
    }

    {
        // CylinderL
        createBuffer_(&mCylinderLVertexBuffer, 0x30fc, (32 * 2 + 2) * kVertexSize);
        createBuffer_(&mCylinderLIndexBuffer, 0x3a44, (32 * 12) * sizeof(u16));

        PrimitiveDrawUtil::Vertex* vtx =
            static_cast<PrimitiveDrawUtil::Vertex*>(nvnBufferMap(&mCylinderLVertexBuffer));
        u16* idx = static_cast<u16*>(nvnBufferMap(&mCylinderLIndexBuffer));
        PrimitiveDrawUtil::setCylinderVertex(vtx, idx, 32);
    }

    createBuffer_(&mUniformBuffer, 0x3e00, mUniformBufferSize);
    mUniformBlockMap = nvnBufferMap(&mUniformBuffer);
}

// NON_MATCHING: the inlined view-projection matrix multiply has a different register allocation
// and instruction schedule; the same operations are performed.
void PrimitiveDrawMgrNvn::beginImpl(DrawContext* context, const Matrix34f& view_mtx,
                                    const Matrix44f& proj_mtx)
{
    if (mUniformBlockFull)
        return;

    u32 offset = mUniformBlock.fetchAddOffset(0x100);
    if (offset + 0x100 - mUniformBlock.getLastSwapOffset() > mUniformBufferSize)
    {
        mUniformBlockFull = true;
        return;
    }

    u32 buffer_offset = offset % mUniformBufferSize;

    NVNcommandBuffer* command_buffer = context->getCommandBuffer()->ToData()->pNvnCommandBuffer;
    nvnCommandBufferBindProgram(command_buffer, &mProgram, NVN_SHADER_STAGE_ALL_GRAPHICS_BITS);
    nvnCommandBufferBindVertexAttribState(
        command_buffer, sizeof(mAttribState) / sizeof(mAttribState[0]), mAttribState);
    nvnCommandBufferBindVertexStreamState(command_buffer, 1, &mStreamState);

    Matrix44f view_proj_mtx;
    view_proj_mtx.setMul(proj_mtx, view_mtx);
    *reinterpret_cast<Matrix44f*>(static_cast<u8*>(mUniformBlockMap) + buffer_offset) =
        view_proj_mtx;

    NVNbufferAddress address = nvnBufferGetAddress(&mUniformBuffer);
    nvnCommandBufferBindUniformBuffer(command_buffer, NVN_SHADER_STAGE_VERTEX, 0,
                                      address + buffer_offset, sizeof(Matrix44f));
}

void PrimitiveDrawMgrNvn::endImpl(DrawContext*) {}

void PrimitiveDrawMgrNvn::drawQuadImpl(DrawContext* context, const Matrix34f& model_mtx,
                                       const Color4f& color0, const Color4f& color1)
{
    drawImpl_(context->getCommandBuffer()->ToData()->pNvnCommandBuffer,
              NVN_DRAW_PRIMITIVE_TRIANGLES, model_mtx, color0, color1, &mQuadVertexBuffer, 4,
              &mQuadIndexBuffer, 6, nullptr, nullptr, nullptr);
}

void PrimitiveDrawMgrNvn::drawQuadImpl(DrawContext* context, const Matrix34f& model_mtx,
                                       const Texture& texture, const Color4f& color0,
                                       const Color4f& color1, const Vector2f& uv0,
                                       const Vector2f& uv1)
{
    drawImpl_(context->getCommandBuffer()->ToData()->pNvnCommandBuffer,
              NVN_DRAW_PRIMITIVE_TRIANGLES, model_mtx, color0, color1, &mQuadVertexBuffer, 4,
              &mQuadIndexBuffer, 6, &texture, &uv0, &uv1);
}

void PrimitiveDrawMgrNvn::drawBoxImpl(DrawContext* context, const Matrix34f& model_mtx,
                                      const Color4f& color0, const Color4f& color1)
{
    drawImpl_(context->getCommandBuffer()->ToData()->pNvnCommandBuffer,
              NVN_DRAW_PRIMITIVE_LINE_LOOP, model_mtx, color0, color1, &mQuadVertexBuffer, 4,
              &mBoxIndexBuffer, 4, nullptr, nullptr, nullptr);
}

void PrimitiveDrawMgrNvn::drawCubeImpl(DrawContext* context, const Matrix34f& model_mtx,
                                       const Color4f& color0, const Color4f& color1)
{
    drawImpl_(context->getCommandBuffer()->ToData()->pNvnCommandBuffer,
              NVN_DRAW_PRIMITIVE_TRIANGLES, model_mtx, color0, color1, &mCubeVertexBuffer, 8,
              &mCubeIndexBuffer, 36, nullptr, nullptr, nullptr);
}

void PrimitiveDrawMgrNvn::drawWireCubeImpl(DrawContext* context, const Matrix34f& model_mtx,
                                           const Color4f& color0, const Color4f& color1)
{
    drawImpl_(context->getCommandBuffer()->ToData()->pNvnCommandBuffer,
              NVN_DRAW_PRIMITIVE_LINE_LOOP, model_mtx, color0, color1, &mWireCubeVertexBuffer, 8,
              &mWireCubeIndexBuffer, 17, nullptr, nullptr, nullptr);
}

void PrimitiveDrawMgrNvn::drawLineImpl(DrawContext* context, const Matrix34f& model_mtx,
                                       const Color4f& color0, const Color4f& color1)
{
    drawImpl_(context->getCommandBuffer()->ToData()->pNvnCommandBuffer,
              NVN_DRAW_PRIMITIVE_LINE_LOOP, model_mtx, color0, color1, &mLineVertexBuffer, 2,
              &mLineIndexBuffer, 2, nullptr, nullptr, nullptr);
}

void PrimitiveDrawMgrNvn::drawSphere4x8Impl(DrawContext* context, const Matrix34f& model_mtx,
                                            const Color4f& color0, const Color4f& color1)
{
    drawImpl_(context->getCommandBuffer()->ToData()->pNvnCommandBuffer,
              NVN_DRAW_PRIMITIVE_TRIANGLES, model_mtx, color0, color1, &mSphereSVertexBuffer,
              4 * 8 + 2, &mSphereSIndexBuffer, 4 * 8 * 6, nullptr, nullptr, nullptr);
}

void PrimitiveDrawMgrNvn::drawSphere8x16Impl(DrawContext* context, const Matrix34f& model_mtx,
                                             const Color4f& color0, const Color4f& color1)
{
    drawImpl_(context->getCommandBuffer()->ToData()->pNvnCommandBuffer,
              NVN_DRAW_PRIMITIVE_TRIANGLES, model_mtx, color0, color1, &mSphereLVertexBuffer,
              8 * 16 + 2, &mSphereLIndexBuffer, 8 * 16 * 6, nullptr, nullptr, nullptr);
}

void PrimitiveDrawMgrNvn::drawDisk16Impl(DrawContext* context, const Matrix34f& model_mtx,
                                         const Color4f& color0, const Color4f& color1)
{
    drawImpl_(context->getCommandBuffer()->ToData()->pNvnCommandBuffer,
              NVN_DRAW_PRIMITIVE_TRIANGLES, model_mtx, color0, color1, &mDiskSVertexBuffer, 16 + 1,
              &mDiskSIndexBuffer, 8 * 6, nullptr, nullptr, nullptr);
}

void PrimitiveDrawMgrNvn::drawDisk32Impl(DrawContext* context, const Matrix34f& model_mtx,
                                         const Color4f& color0, const Color4f& color1)
{
    drawImpl_(context->getCommandBuffer()->ToData()->pNvnCommandBuffer,
              NVN_DRAW_PRIMITIVE_TRIANGLES, model_mtx, color0, color1, &mDiskLVertexBuffer, 32 + 1,
              &mDiskLIndexBuffer, 16 * 6, nullptr, nullptr, nullptr);
}

void PrimitiveDrawMgrNvn::drawCircle16Impl(DrawContext* context, const Matrix34f& model_mtx,
                                           const Color4f& color)
{
    drawImpl_(context->getCommandBuffer()->ToData()->pNvnCommandBuffer,
              NVN_DRAW_PRIMITIVE_LINE_LOOP, model_mtx, color, color, &mDiskSVertexBuffer, 16 + 1,
              &mCircleSIndexBuffer, 16, nullptr, nullptr, nullptr);
}

void PrimitiveDrawMgrNvn::drawCircle32Impl(DrawContext* context, const Matrix34f& model_mtx,
                                           const Color4f& color)
{
    drawImpl_(context->getCommandBuffer()->ToData()->pNvnCommandBuffer,
              NVN_DRAW_PRIMITIVE_LINE_LOOP, model_mtx, color, color, &mDiskLVertexBuffer, 32 + 1,
              &mCircleLIndexBuffer, 32, nullptr, nullptr, nullptr);
}

void PrimitiveDrawMgrNvn::drawCylinder16Impl(DrawContext* context, const Matrix34f& model_mtx,
                                             const Color4f& color0, const Color4f& color1)
{
    drawImpl_(context->getCommandBuffer()->ToData()->pNvnCommandBuffer,
              NVN_DRAW_PRIMITIVE_TRIANGLES, model_mtx, color0, color1, &mCylinderSVertexBuffer,
              16 * 2 + 2, &mCylinderSIndexBuffer, 16 * 12, nullptr, nullptr, nullptr);
}

void PrimitiveDrawMgrNvn::drawCylinder32Impl(DrawContext* context, const Matrix34f& model_mtx,
                                             const Color4f& color0, const Color4f& color1)
{
    drawImpl_(context->getCommandBuffer()->ToData()->pNvnCommandBuffer,
              NVN_DRAW_PRIMITIVE_TRIANGLES, model_mtx, color0, color1, &mCylinderLVertexBuffer,
              32 * 2 + 2, &mCylinderLIndexBuffer, 32 * 12, nullptr, nullptr, nullptr);
}

static_assert(sizeof(PrimitiveDrawMgrNvn) == 0x7c8);
}  // namespace sead
