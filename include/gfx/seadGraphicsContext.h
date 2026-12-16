#pragma once

#include <basis/seadTypes.h>
#include <gfx/seadColor.h>
#include <gfx/seadGraphics.h>

namespace sead
{
class DrawContext;

/// A collection of graphics states (depth/stencil, blending, culling, ...) that can be applied to a
/// DrawContext as a whole.
class GraphicsContext
{
public:
    GraphicsContext();

    void setDepthWriteEnable(bool enable) { mDepthWriteEnable = enable; }
    void setDepthClampEnable(bool enable) { mDepthClampEnable = enable; }

    void setColorMask(u32 mask) { mColorMask = mask; }
    u32 getColorMask() const { return mColorMask; }

    void apply(DrawContext* drawContext) const;
    void applyDepthAndStencilTest(DrawContext* drawContext) const;
    void applyColorMask(DrawContext* drawContext) const;
    void applyBlendAndFastZ(DrawContext* drawContext) const;
    void applyCullingAndPolygonModeAndPolygonOffset(DrawContext* drawContext) const;

    void setDepthTestEnable(bool enable) { mDepthTestEnable = enable; }
    void setBlendEnableMask(u32 mask) { mBlendEnableMask = mask; }
    void setBlendEnable(u32 target, bool enable)
    {
        if (enable)
            mBlendEnableMask |= 1u << target;
        else
            mBlendEnableMask &= ~(1u << target);
    }

private:
    struct BlendTarget
    {
        Graphics::BlendFactor sourceColorFactor;
        Graphics::BlendFactor sourceAlphaFactor;
        Graphics::BlendFactor destinationColorFactor;
        Graphics::BlendFactor destinationAlphaFactor;
        Graphics::BlendEquation colorEquation;
        Graphics::BlendEquation alphaEquation;
    };

    bool mDepthTestEnable;                    // 0x00
    bool mDepthWriteEnable;                   // 0x01
    bool _02;                                 // 0x02
    bool mStencilTestEnable;                  // 0x03
    u32 mBlendEnableMask;                     // 0x04
    Color4f mBlendColor;                      // 0x08
    u32 _18;                                  // 0x18
    u32 mColorMask;                           // 0x1c
    u32 mStencilRef;                          // 0x20
    u32 mStencilValueMask;                    // 0x24
    BlendTarget mBlendTargets[8];             // 0x28
    f32 mPolygonOffsetFactor;                 // 0x58
    f32 mPolygonOffsetUnits;                  // 0x5c
    f32 mPolygonOffsetClamp;                  // 0x60
    Graphics::DepthFunc mDepthFunc;           // 0x64
    Graphics::CullingMode mCullingMode;       // 0x65
    u8 _66;                                   // 0x66
    Graphics::StencilOp mStencilFailOp;       // 0x67
    Graphics::StencilOp mStencilDepthFailOp;  // 0x68
    Graphics::StencilOp mStencilPassOp;       // 0x69
    Graphics::StencilFunc mStencilFunc;       // 0x6a
    Graphics::PolygonMode mPolygonMode;       // 0x6b
    u8 _6c;                                   // 0x6c
    u8 mPolygonOffsetFillEnable;              // 0x6d
    bool mDepthClampEnable;                   // 0x6e
    u32 _70;                                  // 0x70
    [[maybe_unused]] u8 _74[4];               // 0x74
};
static_assert(sizeof(GraphicsContext) == 0x78);

}  // namespace sead
