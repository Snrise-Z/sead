#include <gfx/seadPrimitiveRenderer.h>

namespace sead
{
SEAD_SINGLETON_DISPOSER_IMPL(PrimitiveRenderer)

void PrimitiveDrawer::QuadArg::setColor(const Color4f& color0, const Color4f& color1)
{
    mHorizontal = false;
    mColor0 = color0;
    mColor1 = color1;
}

void PrimitiveDrawer::QuadArg::setColorHorizontal(const Color4f& color0, const Color4f& color1)
{
    mHorizontal = true;
    mColor0 = color0;
    mColor1 = color1;
}

PrimitiveRenderer::PrimitiveRenderer()
    : mDrawer(nullptr), mCameraMatrix(Matrix34f::ident), mProjection(Matrix44f::ident),
      mModelMatrix(Matrix34f::ident)
{
}

PrimitiveRenderer::~PrimitiveRenderer() {}

void PrimitiveRenderer::prepare(Heap* heap, const SafeString& path)
{
    PrimitiveDrawer::prepareMgr(heap, path);
}

}  // namespace sead
