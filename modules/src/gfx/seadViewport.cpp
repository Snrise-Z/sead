#include <gfx/seadViewport.h>

#include <gfx/seadCamera.h>
#include <gfx/seadDrawContext.h>
#include <gfx/seadFrameBuffer.h>
#include <gfx/seadProjection.h>
#include <math/seadVector.h>
#include <nvn/nvn.h>
#include <nvn/nvn_FuncPtrInline.h>

namespace sead
{
Viewport::Viewport() : mDevicePosture(Graphics::sDefaultDevicePosture), mDepthRange(0.0f, 1.0f)
{
    setUndef();
}

Viewport::Viewport(float left, float top, float width, float height)
    : BoundBox2f(left, top, left + width, top + height),
      mDevicePosture(Graphics::sDefaultDevicePosture), mDepthRange(0.0f, 1.0f)
{
}

Viewport::Viewport(const BoundBox2f& parent)
    : BoundBox2f(parent), mDevicePosture(Graphics::sDefaultDevicePosture), mDepthRange(0.0f, 1.0f)
{
}

Viewport::Viewport(const LogicalFrameBuffer& buffer)
    : mDevicePosture(Graphics::sDefaultDevicePosture), mDepthRange(0.0f, 1.0f)
{
    setByFrameBuffer(buffer);
}

void Viewport::setByFrameBuffer(const LogicalFrameBuffer& buffer)
{
    switch (mDevicePosture)
    {
    case Graphics::cDevicePosture_Same:
    case Graphics::cDevicePosture_RotateHalfAround:
    case Graphics::cDevicePosture_FlipX:
    case Graphics::cDevicePosture_FlipY:
        set(0.0f, 0.0f, buffer.getVirtualSize().x, buffer.getVirtualSize().y);
        break;
    case Graphics::cDevicePosture_RotateRight:
    case Graphics::cDevicePosture_RotateLeft:
        set(0.0f, 0.0f, buffer.getVirtualSize().y, buffer.getVirtualSize().x);
        break;
    }
}

// NON_MATCHING: identical logic; only register allocation and instruction scheduling differ
void Viewport::apply(DrawContext* context, const LogicalFrameBuffer& buffer) const
{
    Vector2f pos;
    getOnFrameBufferPos(&pos, buffer);

    Vector2f size;
    getOnFrameBufferSize(&size, buffer);

    pos.y = buffer.getPhysicalArea().getSizeY() - size.y - pos.y;

    NVNcommandBuffer* commandBuffer = context->getCommandBuffer()->ToData()->pNvnCommandBuffer;

    nvnCommandBufferSetScissor(commandBuffer, static_cast<s32>(pos.x), static_cast<s32>(pos.y),
                               static_cast<u32>(size.x), static_cast<u32>(size.y));
    nvnCommandBufferSetViewport(commandBuffer, static_cast<s32>(pos.x), static_cast<s32>(pos.y),
                                static_cast<u32>(size.x), static_cast<u32>(size.y));
    nvnCommandBufferSetDepthRange(commandBuffer, mDepthRange.x, mDepthRange.y);
}

// NON_MATCHING: identical logic; the compiler shares the tails of equivalent switch cases and
// assigns registers differently
void Viewport::getOnFrameBufferPos(Vector2f* out, const LogicalFrameBuffer& buffer) const
{
    out->x = getMin().x;
    out->y = getMin().y;

    switch (mDevicePosture)
    {
    case Graphics::cDevicePosture_Same:
        break;
    case Graphics::cDevicePosture_RotateRight:
        out->x = getMin().y;
        out->y = buffer.getVirtualSize().y - getSizeX() - getMin().x;
        break;
    case Graphics::cDevicePosture_RotateLeft:
        out->x = buffer.getVirtualSize().x - getSizeY() - getMin().y;
        out->y = getMin().x;
        break;
    case Graphics::cDevicePosture_RotateHalfAround:
        out->x = buffer.getVirtualSize().x - getSizeX() - getMin().x;
        out->y = buffer.getVirtualSize().y - getSizeY() - getMin().y;
        break;
    case Graphics::cDevicePosture_FlipX:
        out->x = buffer.getVirtualSize().x - getSizeX() - getMin().x;
        break;
    case Graphics::cDevicePosture_FlipY:
        out->y = buffer.getVirtualSize().y - getSizeY() - getMin().y;
        break;
    }

    out->x = out->x / buffer.getVirtualSize().x;
    out->y = out->y / buffer.getVirtualSize().y;
    out->x = out->x * buffer.getPhysicalArea().getSizeX();
    out->y = out->y * buffer.getPhysicalArea().getSizeY();
    out->x += buffer.getPhysicalArea().getMin().x;
    out->y += buffer.getPhysicalArea().getMin().y;
}

void Viewport::getOnFrameBufferSize(Vector2f* out, const LogicalFrameBuffer& buffer) const
{
    const f32 sizeX = getSizeX();
    const f32 sizeY = getSizeY();

    out->x = sizeX;
    out->y = sizeY;

    if (mDevicePosture == Graphics::cDevicePosture_RotateRight ||
        mDevicePosture == Graphics::cDevicePosture_RotateLeft)
    {
        out->x = sizeY;
        out->y = sizeX;
    }

    out->x = out->x / buffer.getVirtualSize().x;
    out->y = out->y / buffer.getVirtualSize().y;
    out->x = out->x * buffer.getPhysicalArea().getSizeX();
    out->y = out->y * buffer.getPhysicalArea().getSizeY();
}

void Viewport::applyViewport(DrawContext* context, const LogicalFrameBuffer& buffer) const
{
    Vector2f pos;
    getOnFrameBufferPos(&pos, buffer);

    Vector2f size;
    getOnFrameBufferSize(&size, buffer);

    pos.y = buffer.getPhysicalArea().getSizeY() - size.y - pos.y;

    NVNcommandBuffer* commandBuffer = context->getCommandBuffer()->ToData()->pNvnCommandBuffer;

    nvnCommandBufferSetViewport(commandBuffer, static_cast<s32>(pos.x), static_cast<s32>(pos.y),
                                static_cast<u32>(size.x), static_cast<u32>(size.y));
    nvnCommandBufferSetDepthRange(commandBuffer, mDepthRange.x, mDepthRange.y);
}

void Viewport::applyScissor(DrawContext* context, const LogicalFrameBuffer& buffer) const
{
    Vector2f pos;
    getOnFrameBufferPos(&pos, buffer);

    Vector2f size;
    getOnFrameBufferSize(&size, buffer);

    pos.y = buffer.getPhysicalArea().getSizeY() - size.y - pos.y;

    NVNcommandBuffer* commandBuffer = context->getCommandBuffer()->ToData()->pNvnCommandBuffer;

    nvnCommandBufferSetScissor(commandBuffer, static_cast<s32>(pos.x), static_cast<s32>(pos.y),
                               static_cast<u32>(size.x), static_cast<u32>(size.y));
}

void Viewport::project(Vector2f* out, const Vector3f& pos) const
{
    out->x = getHalfSizeX() * pos.x;
    out->y = getHalfSizeY() * pos.y;
}

void Viewport::project(Vector2f* out, const Vector2f& pos) const
{
    out->x = getHalfSizeX() * pos.x;
    out->y = getHalfSizeY() * pos.y;
}

void Viewport::unproject(Vector3f* worldPos, const Vector2f& screenPos,
                         const Projection& projection, const Camera& camera) const
{
    Vector3f ndc;
    ndc.x = screenPos.x / getHalfSizeX();
    ndc.y = screenPos.y / getHalfSizeY();
    ndc.z = 0.0f;
    projection.unproject(worldPos, ndc, camera);
}

void Viewport::unprojectRay(Ray<Vector3f>* ray, const Vector2f& screenPos,
                            const Projection& projection, const Camera& camera) const
{
    Vector3f ndc;
    ndc.x = screenPos.x / getHalfSizeX();
    ndc.y = screenPos.y / getHalfSizeY();
    ndc.z = 0.0f;
    projection.unprojectRay(ray, ndc, camera);
}
}  // namespace sead
