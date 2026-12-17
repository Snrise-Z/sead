#pragma once

#include <gfx/seadFrameBuffer.h>
#include <nvn/nvn.h>

namespace sead
{
class Heap;

class FrameBufferNvn : public FrameBuffer
{
    SEAD_RTTI_OVERRIDE(FrameBufferNvn, FrameBuffer)
public:
    FrameBufferNvn(const Vector2f& virtual_size, f32 physical_x, f32 physical_y, u32 physical_w,
                   u32 physical_h, NVNtexture* color_texture, NVNtexture* depth_stencil_texture)
        : FrameBuffer(virtual_size, physical_x, physical_y, physical_w, physical_h),
          mColorTexture(color_texture), mDepthStencilTexture(depth_stencil_texture)
    {
    }

    ~FrameBufferNvn() override;

    void clear(DrawContext* draw_context, u32 clr_flag, const Color4f& color, f32 depth,
               u32 stencil) const override;
    void copyToDisplayBuffer(DrawContext* draw_context,
                             const DisplayBuffer* display_buffer) const override;
    void bindImpl_(DrawContext* draw_context) const override;

    static FrameBufferNvn* create(Heap* heap, const Vector2f& virtual_size, u32 width, u32 height);

private:
    NVNtexture* mColorTexture;         // 0x20
    NVNtexture* mDepthStencilTexture;  // 0x28
};
static_assert(sizeof(FrameBufferNvn) == 0x30);

}  // namespace sead
