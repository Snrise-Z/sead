#include "gfx/seadGraphicsContext.h"

#include "gfx/seadDrawContext.h"
#include "nvn/nvn.h"
#include "nvn/nvn_FuncPtrInline.h"

namespace sead
{
// NON_MATCHING: identical logic; only register allocation and instruction scheduling differ
GraphicsContext::GraphicsContext()
{
    mDepthTestEnable = true;
    mDepthWriteEnable = true;
    mAlphaTestEnable = false;
    mStencilTestEnable = false;
    mBlendEnableMask = 0xFF;
    mBlendConstantColor = Color4f(1.0f, 1.0f, 1.0f, 1.0f);
    mAlphaTestRef = 0.0f;
    mColorMask = 0xFFFFFFFF;
    mStencilTestRef = 0;
    mStencilTestMask = 0xFFFFFFFF;

    for (s32 i = 0; i < 8; ++i)
    {
        BlendTarget& target = mBlendTargets[i];
        target.sourceColorFactor = static_cast<Graphics::BlendFactor>(NVN_BLEND_FUNC_SRC_ALPHA);
        target.sourceAlphaFactor = static_cast<Graphics::BlendFactor>(NVN_BLEND_FUNC_SRC_ALPHA);
        target.destinationColorFactor =
            static_cast<Graphics::BlendFactor>(NVN_BLEND_FUNC_ONE_MINUS_SRC_ALPHA);
        target.destinationAlphaFactor =
            static_cast<Graphics::BlendFactor>(NVN_BLEND_FUNC_ONE_MINUS_SRC_ALPHA);
        target.colorEquation = static_cast<Graphics::BlendEquation>(NVN_BLEND_EQUATION_ADD);
        target.alphaEquation = static_cast<Graphics::BlendEquation>(NVN_BLEND_EQUATION_ADD);
    }

    mPolygonOffsetFactor = 0.0f;
    mPolygonOffsetUnits = 0.0f;
    mPolygonOffsetClamp = 0.0f;
    mDepthFunc = static_cast<Graphics::DepthFunc>(NVN_DEPTH_FUNC_LEQUAL);
    mCullingMode = static_cast<Graphics::CullingMode>(NVN_FACE_BACK);
    mAlphaTestFunc = static_cast<Graphics::AlphaFunc>(NVN_ALPHA_FUNC_GREATER);
    mStencilOpFail = static_cast<Graphics::StencilOp>(NVN_STENCIL_OP_KEEP);
    mStencilOpZFail = static_cast<Graphics::StencilOp>(NVN_STENCIL_OP_KEEP);
    mStencilOpZPass = static_cast<Graphics::StencilOp>(NVN_STENCIL_OP_KEEP);
    mStencilTestFunc = static_cast<Graphics::StencilFunc>(NVN_STENCIL_FUNC_NEVER);
    mPolygonModeFront = static_cast<Graphics::PolygonMode>(NVN_POLYGON_MODE_FILL);
    mPolygonModeBack = static_cast<Graphics::PolygonMode>(NVN_POLYGON_MODE_FILL);
    mPolygonOffsetFillEnable = false;
    mDepthClampEnable = false;
    mReserved = 0xFFFFFFFF;
}

__attribute__((always_inline)) void
GraphicsContext::applyDepthAndStencilTest(DrawContext* drawContext) const
{
    NVNdepthStencilState state;
    nvnDepthStencilStateSetDepthTestEnable(&state, mDepthTestEnable);
    nvnDepthStencilStateSetDepthWriteEnable(&state, mDepthWriteEnable);
    nvnDepthStencilStateSetDepthFunc(&state, static_cast<NVNdepthFunc>(mDepthFunc));
    nvnDepthStencilStateSetStencilTestEnable(&state, mStencilTestEnable);
    nvnDepthStencilStateSetStencilFunc(&state, NVN_FACE_FRONT_AND_BACK,
                                       static_cast<NVNstencilFunc>(mStencilTestFunc));
    nvnDepthStencilStateSetStencilOp(
        &state, NVN_FACE_FRONT_AND_BACK, static_cast<NVNstencilOp>(mStencilOpFail),
        static_cast<NVNstencilOp>(mStencilOpZFail), static_cast<NVNstencilOp>(mStencilOpZPass));

    nvnCommandBufferBindDepthStencilState(
        drawContext->getCommandBuffer()->ToData()->pNvnCommandBuffer, &state);

    if (mStencilTestEnable)
    {
        nvnCommandBufferSetStencilValueMask(
            drawContext->getCommandBuffer()->ToData()->pNvnCommandBuffer, NVN_FACE_FRONT_AND_BACK,
            mStencilTestMask);
        nvnCommandBufferSetStencilMask(drawContext->getCommandBuffer()->ToData()->pNvnCommandBuffer,
                                       NVN_FACE_FRONT_AND_BACK, 0xFF);
        nvnCommandBufferSetStencilRef(drawContext->getCommandBuffer()->ToData()->pNvnCommandBuffer,
                                      NVN_FACE_FRONT_AND_BACK, mStencilTestRef);
    }
}

__attribute__((always_inline)) void GraphicsContext::applyColorMask(DrawContext* drawContext) const
{
    NVNchannelMaskState state;
    for (s32 i = 0; i < 8; ++i)
    {
        const u32 mask = mColorMask >> (i * 4);
        nvnChannelMaskStateSetChannelMask(&state, i, mask & 1, (mask >> 1) & 1, (mask >> 2) & 1,
                                          (mask >> 3) & 1);
    }

    nvnCommandBufferBindChannelMaskState(
        drawContext->getCommandBuffer()->ToData()->pNvnCommandBuffer, &state);
}

// NON_MATCHING: identical logic; the blend target array is addressed through a running pointer
// rather than an index, and register allocation differs
__attribute__((always_inline)) void
GraphicsContext::applyBlendAndFastZ(DrawContext* drawContext) const
{
    NVNcommandBuffer* commandBuffer = drawContext->getCommandBuffer()->ToData()->pNvnCommandBuffer;
    NVNblendState blendState;
    NVNcolorState colorState;
    nvnBlendStateSetDefaults(&blendState);
    nvnColorStateSetDefaults(&colorState);

    if (mBlendEnableMask)
    {
        for (s32 i = 0; i < 8; ++i)
        {
            if ((mBlendEnableMask >> i) & 1)
            {
                nvnColorStateSetBlendEnable(&colorState, i, NVNboolean(1));
                nvnBlendStateSetBlendTarget(&blendState, i);

                nvnBlendStateSetBlendFunc(
                    &blendState, static_cast<NVNblendFunc>(mBlendTargets[i].sourceColorFactor),
                    static_cast<NVNblendFunc>(mBlendTargets[i].destinationColorFactor),
                    static_cast<NVNblendFunc>(mBlendTargets[i].sourceAlphaFactor),
                    static_cast<NVNblendFunc>(mBlendTargets[i].destinationAlphaFactor));
                nvnBlendStateSetBlendEquation(
                    &blendState, static_cast<NVNblendEquation>(mBlendTargets[i].colorEquation),
                    static_cast<NVNblendEquation>(mBlendTargets[i].alphaEquation));
                nvnCommandBufferBindBlendState(commandBuffer, &blendState);
            }
        }
    }

    nvnColorStateSetLogicOp(&colorState, NVN_LOGIC_OP_COPY);
    nvnCommandBufferBindColorState(commandBuffer, &colorState);
}

__attribute__((always_inline)) void
GraphicsContext::applyCullingAndPolygonModeAndPolygonOffset(DrawContext* drawContext) const
{
    NVNpolygonState state;
    nvnPolygonStateSetCullFace(&state, static_cast<NVNface>(mCullingMode));
    nvnPolygonStateSetFrontFace(&state, NVN_FRONT_FACE_CCW);
    nvnPolygonStateSetPolygonMode(&state, static_cast<NVNpolygonMode>(mPolygonModeFront));
    nvnPolygonStateSetPolygonOffsetEnables(&state, (mPolygonOffsetFillEnable & 1) << 2);

    nvnCommandBufferBindPolygonState(drawContext->getCommandBuffer()->ToData()->pNvnCommandBuffer,
                                     &state);
    nvnCommandBufferSetPolygonOffsetClamp(
        drawContext->getCommandBuffer()->ToData()->pNvnCommandBuffer, mPolygonOffsetFactor,
        mPolygonOffsetUnits, mPolygonOffsetClamp);
}

// NON_MATCHING: identical logic (the helpers are force-inlined as in the original); only stack
// slot layout and register allocation differ
void GraphicsContext::apply(DrawContext* drawContext) const
{
    applyBlendAndFastZ(drawContext);
    nvnCommandBufferSetBlendColor(drawContext->getCommandBuffer()->ToData()->pNvnCommandBuffer,
                                  &mBlendConstantColor.r);
    applyColorMask(drawContext);
    applyDepthAndStencilTest(drawContext);
    applyCullingAndPolygonModeAndPolygonOffset(drawContext);
    nvnCommandBufferSetDepthClamp(drawContext->getCommandBuffer()->ToData()->pNvnCommandBuffer,
                                  mDepthClampEnable);
}

}  // namespace sead
