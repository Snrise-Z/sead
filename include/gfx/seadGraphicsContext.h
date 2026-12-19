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

    void apply(DrawContext* drawContext) const;
    void applyDepthAndStencilTest(DrawContext* drawContext) const;
    void applyColorMask(DrawContext* drawContext) const;
    void applyBlendAndFastZ(DrawContext* drawContext) const;
    void applyCullingAndPolygonModeAndPolygonOffset(DrawContext* drawContext) const;

    void setDepthTestEnable(bool enable) { mDepthTestEnable = enable; }
    bool getDepthTestEnable() const { return mDepthTestEnable; }

    void setDepthWriteEnable(bool enable) { mDepthWriteEnable = enable; }
    bool getDepthWriteEnable() const { return mDepthWriteEnable; }

    void setDepthFunc(Graphics::DepthFunc func) { mDepthFunc = func; }
    Graphics::DepthFunc getDepthFunc() const { return mDepthFunc; }

    void setDepthClampEnable(bool enable) { mDepthClampEnable = enable; }
    bool getDepthClampEnable() const { return mDepthClampEnable; }

    void setCullingMode(Graphics::CullingMode mode) { mCullingMode = mode; }
    Graphics::CullingMode getCullingMode() const { return mCullingMode; }

    void setPolygonMode(Graphics::PolygonMode front, Graphics::PolygonMode back)
    {
        mPolygonModeFront = front;
        mPolygonModeBack = back;
    }
    Graphics::PolygonMode getPolygonModeFront() const { return mPolygonModeFront; }
    Graphics::PolygonMode getPolygonModeBack() const { return mPolygonModeBack; }

    void setPolygonOffset(f32 factor, f32 units, f32 clamp)
    {
        mPolygonOffsetFactor = factor;
        mPolygonOffsetUnits = units;
        mPolygonOffsetClamp = clamp;
    }
    f32 getPolygonOffsetFactor() const { return mPolygonOffsetFactor; }
    f32 getPolygonOffsetUnits() const { return mPolygonOffsetUnits; }
    f32 getPolygonOffsetClamp() const { return mPolygonOffsetClamp; }

    /// Enables or disables polygon offset for filled polygons. The flag is bit 0 of the polygon
    /// offset enable mask.
    void setPolygonOffsetEnable(bool enable)
    {
        if (enable)
            mPolygonOffsetFillEnable |= 1;
        else
            mPolygonOffsetFillEnable &= ~1;
    }
    bool getPolygonOffsetEnable() const { return (mPolygonOffsetFillEnable & 1) != 0; }

    void setAlphaTestEnable(bool enable) { mAlphaTestEnable = enable; }
    bool getAlphaTestEnable() const { return mAlphaTestEnable; }

    void setAlphaTestFunc(Graphics::AlphaFunc func, f32 ref)
    {
        mAlphaTestFunc = func;
        mAlphaTestRef = ref;
    }
    Graphics::AlphaFunc getAlphaTestFunc() const { return mAlphaTestFunc; }
    f32 getAlphaTestRef() const { return mAlphaTestRef; }

    void setStencilTestEnable(bool enable) { mStencilTestEnable = enable; }
    bool getStencilTestEnable() const { return mStencilTestEnable; }

    void setStencilTestFunc(Graphics::StencilFunc func, s32 ref, u32 mask)
    {
        mStencilTestFunc = func;
        mStencilTestRef = ref;
        mStencilTestMask = mask;
    }
    Graphics::StencilFunc getStencilTestFunc() const { return mStencilTestFunc; }
    s32 getStencilTestRef() const { return mStencilTestRef; }
    u32 getStencilTestMask() const { return mStencilTestMask; }

    void setStencilTestOp(Graphics::StencilOp fail, Graphics::StencilOp zfail,
                          Graphics::StencilOp zpass)
    {
        mStencilOpFail = fail;
        mStencilOpZFail = zfail;
        mStencilOpZPass = zpass;
    }
    Graphics::StencilOp getStencilTestOpFail() const { return mStencilOpFail; }
    Graphics::StencilOp getStencilTestOpZFail() const { return mStencilOpZFail; }
    Graphics::StencilOp getStencilTestOpZPass() const { return mStencilOpZPass; }

    void setBlendEnableMask(u32 mask) { mBlendEnableMask = mask; }
    u32 getBlendEnableMask() const { return mBlendEnableMask; }

    /// Enables or disables blending for the render target \a target.
    void setBlendEnable(u32 target, bool enable)
    {
        if (enable)
            mBlendEnableMask |= 1u << target;
        else
            mBlendEnableMask &= ~(1u << target);
    }

    /// Sets the source and destination blend factor of the render target \a target for colour and
    /// alpha alike.
    void setBlendFactor(u32 target, Graphics::BlendFactor srcFactor,
                        Graphics::BlendFactor dstFactor)
    {
        setBlendFactorSeparate(target, srcFactor, dstFactor, srcFactor, dstFactor);
    }

    /// Sets the source and destination blend factor of the render target \a target separately for
    /// colour and alpha.
    void setBlendFactorSeparate(u32 target, Graphics::BlendFactor srcColorFactor,
                                Graphics::BlendFactor dstColorFactor,
                                Graphics::BlendFactor srcAlphaFactor,
                                Graphics::BlendFactor dstAlphaFactor)
    {
        BlendTarget& blendTarget = mBlendTargets[target];
        blendTarget.sourceColorFactor = srcColorFactor;
        blendTarget.sourceAlphaFactor = srcAlphaFactor;
        blendTarget.destinationColorFactor = dstColorFactor;
        blendTarget.destinationAlphaFactor = dstAlphaFactor;
    }

    /// Sets the blend equation of the render target \a target for colour and alpha alike.
    void setBlendEquation(u32 target, Graphics::BlendEquation equation)
    {
        setBlendEquationSeparate(target, equation, equation);
    }

    /// Sets the blend equation of the render target \a target separately for colour and alpha.
    void setBlendEquationSeparate(u32 target, Graphics::BlendEquation colorEquation,
                                  Graphics::BlendEquation alphaEquation)
    {
        BlendTarget& blendTarget = mBlendTargets[target];
        blendTarget.colorEquation = colorEquation;
        blendTarget.alphaEquation = alphaEquation;
    }

    void setBlendConstantColor(const Color4f& color) { mBlendConstantColor = color; }
    const Color4f& getBlendConstantColor() const { return mBlendConstantColor; }

    void setColorMask(u32 mask) { mColorMask = mask; }
    u32 getColorMask() const { return mColorMask; }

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
    bool mAlphaTestEnable;                    // 0x02
    bool mStencilTestEnable;                  // 0x03
    u32 mBlendEnableMask;                     // 0x04
    Color4f mBlendConstantColor;              // 0x08
    f32 mAlphaTestRef;                        // 0x18
    u32 mColorMask;                           // 0x1c
    u32 mStencilTestRef;                      // 0x20
    u32 mStencilTestMask;                     // 0x24
    BlendTarget mBlendTargets[8];             // 0x28
    f32 mPolygonOffsetFactor;                 // 0x58
    f32 mPolygonOffsetUnits;                  // 0x5c
    f32 mPolygonOffsetClamp;                  // 0x60
    Graphics::DepthFunc mDepthFunc;           // 0x64
    Graphics::CullingMode mCullingMode;       // 0x65
    Graphics::AlphaFunc mAlphaTestFunc;       // 0x66
    Graphics::StencilOp mStencilOpFail;       // 0x67
    Graphics::StencilOp mStencilOpZFail;      // 0x68
    Graphics::StencilOp mStencilOpZPass;      // 0x69
    Graphics::StencilFunc mStencilTestFunc;   // 0x6a
    Graphics::PolygonMode mPolygonModeFront;  // 0x6b
    Graphics::PolygonMode mPolygonModeBack;   // 0x6c
    u8 mPolygonOffsetFillEnable;              // 0x6d
    bool mDepthClampEnable;                   // 0x6e
    u32 mReserved;                            // 0x70
    [[maybe_unused]] u8 _74[4];               // 0x74
};
static_assert(sizeof(GraphicsContext) == 0x78);

}  // namespace sead
