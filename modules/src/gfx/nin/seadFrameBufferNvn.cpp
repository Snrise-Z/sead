#include <gfx/nin/seadFrameBufferNvn.h>

#include <gfx/nin/seadDisplayBufferNvn.h>
#include <gfx/nin/seadGraphicsNvn.h>
#include <gfx/seadDrawContext.h>
#include <heap/seadHeap.h>
#include <math/seadVector.h>
#include <nvn/nvn_FuncPtrInline.h>
#include <thread/seadCriticalSection.h>

namespace sead
{
FrameBufferNvn::~FrameBufferNvn() = default;

void FrameBufferNvn::clear(DrawContext* draw_context, u32 clr_flag, const Color4f& color, f32 depth,
                           u32 stencil) const
{
    if (clr_flag & cColor)
        nvnCommandBufferClearColor(draw_context->getCommandBuffer()->ToData()->pNvnCommandBuffer, 0,
                                   reinterpret_cast<const float*>(&color),
                                   NVN_CLEAR_COLOR_MASK_RGBA);

    if (clr_flag & (cDepth | cStencil))
        nvnCommandBufferClearDepthStencil(
            draw_context->getCommandBuffer()->ToData()->pNvnCommandBuffer, depth,
            (clr_flag & cDepth) != 0, stencil, (clr_flag & cStencil) != 0);
}

void FrameBufferNvn::copyToDisplayBuffer(DrawContext* draw_context,
                                         const DisplayBuffer* display_buffer) const
{
    const DisplayBufferNvn* display_buffer_nvn =
        static_cast<const DisplayBufferNvn*>(display_buffer);

    NVNcopyRegion src_region;
    src_region.xoffset = 0;
    src_region.yoffset = 0;
    src_region.zoffset = 0;
    src_region.width = static_cast<s32>(getPhysicalArea().getSizeX());
    src_region.height = static_cast<s32>(getPhysicalArea().getSizeY());
    src_region.depth = 1;

    NVNcopyRegion dst_region;
    dst_region.xoffset = 0;
    dst_region.yoffset = 0;
    dst_region.zoffset = 0;
    dst_region.width = static_cast<s32>(display_buffer->getVirtualSize().x);
    dst_region.height = static_cast<s32>(display_buffer->getVirtualSize().y);
    dst_region.depth = 1;

    nvnCommandBufferCopyTextureToTexture(
        draw_context->getCommandBuffer()->ToData()->pNvnCommandBuffer, mColorTexture, nullptr,
        &src_region, display_buffer_nvn->getTexture(), nullptr, &dst_region,
        NVN_COPY_FLAGS_LINEAR_FILTER_BIT);
}

// NON_MATCHING: identical logic; the graphics singleton is reloaded in a different order, so the
// resulting register allocation and instruction scheduling differ.
FrameBufferNvn* FrameBufferNvn::create(Heap* heap, const Vector2f& virtual_size, u32 width,
                                       u32 height)
{
    NVNdevice* device = GraphicsNvn::instance()->getNvnDevice();

    NVNtextureBuilder color_texture_builder;
    nvnTextureBuilderSetDevice(&color_texture_builder, device);
    nvnTextureBuilderSetDefaults(&color_texture_builder);
    nvnTextureBuilderSetSize2D(&color_texture_builder, width, height);
    nvnTextureBuilderSetTarget(&color_texture_builder, NVN_TEXTURE_TARGET_2D);
    nvnTextureBuilderSetFormat(&color_texture_builder, NVN_FORMAT_RGBA8);
    nvnTextureBuilderSetFlags(&color_texture_builder, NVN_TEXTURE_FLAGS_COMPRESSIBLE);

    NVNtextureBuilder depth_stencil_texture_builder = color_texture_builder;
    nvnTextureBuilderSetFormat(&depth_stencil_texture_builder, NVN_FORMAT_DEPTH24_STENCIL8);

    NVNmemoryPool* memory_pool = new (heap) NVNmemoryPool;
    NVNtexture* color_texture = new (heap) NVNtexture;
    NVNtexture* depth_stencil_texture = new (heap) NVNtexture;

    const size_t color_storage_size = nvnTextureBuilderGetStorageSize(&color_texture_builder);
    const size_t storage_alignment =
        nvnTextureBuilderGetStorageAlignment(&depth_stencil_texture_builder);
    const size_t aligned_color_storage_size =
        color_storage_size + storage_alignment - 1 -
        (color_storage_size + storage_alignment - 1) % storage_alignment;
    const size_t depth_storage_size =
        nvnTextureBuilderGetStorageSize(&depth_stencil_texture_builder);
    const size_t storage_size =
        (aligned_color_storage_size + depth_storage_size + 0xFFF) & ~size_t(0xFFF);

    NVNmemoryPoolBuilder memory_pool_builder;
    nvnMemoryPoolBuilderSetDefaults(&memory_pool_builder);
    nvnMemoryPoolBuilderSetDevice(&memory_pool_builder, device);
    nvnMemoryPoolBuilderSetFlags(&memory_pool_builder, NVN_MEMORY_POOL_FLAGS_CPU_NO_ACCESS |
                                                           NVN_MEMORY_POOL_FLAGS_GPU_CACHED |
                                                           NVN_MEMORY_POOL_FLAGS_COMPRESSIBLE);

    void* storage = new (heap, 0x1000) u8[storage_size];
    nvnMemoryPoolBuilderSetStorage(&memory_pool_builder, storage, storage_size);
    nvnMemoryPoolInitialize(memory_pool, &memory_pool_builder);

    nvnTextureBuilderSetStorage(&color_texture_builder, memory_pool, 0);
    nvnTextureInitialize(color_texture, &color_texture_builder);

    GraphicsNvn::instance()->getCriticalSection2()->lock();
    s32 color_texture_id = GraphicsNvn::instance()->getNewTextureId();
    nvnTexturePoolRegisterTexture(GraphicsNvn::instance()->getTexturePool(), color_texture_id,
                                  color_texture, nullptr);
    GraphicsNvn::instance()->getCriticalSection2()->unlock();

    const size_t color_texture_size = nvnTextureBuilderGetStorageSize(&color_texture_builder);
    const size_t texture_alignment =
        nvnTextureBuilderGetStorageAlignment(&depth_stencil_texture_builder);
    const size_t depth_storage_offset =
        (color_texture_size + texture_alignment - 1) / texture_alignment * texture_alignment;

    nvnTextureBuilderSetStorage(&depth_stencil_texture_builder, memory_pool, depth_storage_offset);
    nvnTextureInitialize(depth_stencil_texture, &depth_stencil_texture_builder);

    GraphicsNvn::instance()->getCriticalSection2()->lock();
    s32 depth_stencil_texture_id = GraphicsNvn::instance()->getNewTextureId();
    nvnTexturePoolRegisterTexture(GraphicsNvn::instance()->getTexturePool(),
                                  depth_stencil_texture_id, depth_stencil_texture, nullptr);
    GraphicsNvn::instance()->getCriticalSection2()->unlock();

    return new (heap) FrameBufferNvn(virtual_size, 0.0f, 0.0f, width, height, color_texture,
                                     depth_stencil_texture);
}

void FrameBufferNvn::bindImpl_(DrawContext* draw_context) const
{
    nvnCommandBufferSetRenderTargets(draw_context->getCommandBuffer()->ToData()->pNvnCommandBuffer,
                                     1, &mColorTexture, nullptr, mDepthStencilTexture, nullptr);
}

}  // namespace sead
