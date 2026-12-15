#include <gfx/seadPrimitiveRenderer.h>

#include <gfx/nvn/seadPrimitiveDrawMgrNvn.h>
#include <gfx/seadCamera.h>
#include <gfx/seadProjection.h>
#include <math/seadQuat.h>

namespace sead
{
PrimitiveDrawer::PrimitiveDrawer(DrawContext* context)
    : mModel(const_cast<Matrix34f*>(&Matrix34f::ident)),
      mCamera(const_cast<Matrix34f*>(&Matrix34f::ident)),
      mProjection(const_cast<Matrix44f*>(&Matrix44f::ident)), mDrawContext(context)
{
}

PrimitiveDrawer::~PrimitiveDrawer() {}

PrimitiveDrawMgrNvn* PrimitiveDrawer::getDrawMgr_()
{
    return PrimitiveDrawMgrNvn::instance();
}

void PrimitiveDrawer::prepareMgr(Heap* heap, const SafeString& path)
{
    PrimitiveDrawMgrNvn::createInstance(heap)->prepareImpl(heap, path);
}

void PrimitiveDrawer::setCamera(const Camera* camera)
{
    mCamera = const_cast<Matrix34f*>(&camera->getMatrix());
}

void PrimitiveDrawer::setProjection(const Projection* projection)
{
    mProjection = const_cast<Matrix44f*>(&projection->getDeviceProjectionMatrix());
}

void PrimitiveDrawer::setModelMatrix(const Matrix34f* modelMtx)
{
    mModel = const_cast<Matrix34f*>(modelMtx);
}

void PrimitiveDrawer::setDrawContext(DrawContext* context)
{
    mDrawContext = context;
}

void PrimitiveDrawer::begin()
{
    getDrawMgr_()->beginImpl(mDrawContext, *mCamera, *mProjection);
}

void PrimitiveDrawer::end()
{
    getDrawMgr_()->endImpl(mDrawContext);
}

void PrimitiveDrawer::drawQuad(const Color4f& color0, const Color4f& color1)
{
    getDrawMgr_()->drawQuadImpl(mDrawContext, *mModel, color0, color1);
}

void PrimitiveDrawer::drawBox(const Color4f& color0, const Color4f& color1)
{
    getDrawMgr_()->drawBoxImpl(mDrawContext, *mModel, color0, color1);
}

void PrimitiveDrawer::drawCylinder32(const Color4f& color0, const Color4f& color1)
{
    getDrawMgr_()->drawCylinder32Impl(mDrawContext, *mModel, color0, color1);
}

// NON_MATCHING: the generated operations are identical; only instruction scheduling and
// register allocation of the inlined Matrix34 multiply differ.
void PrimitiveDrawer::drawQuad(const QuadArg& arg)
{
    Matrix34f mtx;
    if (arg.mHorizontal)
        mtx.makeSRT(Vector3f(arg.mSize.y, arg.mSize.x, 1.0f), Vector3f(0.0f, 0.0f, M_PI / 2),
                    arg.mCenter);
    else
        mtx.makeST(Vector3f(arg.mSize.x, arg.mSize.y, 1.0f), arg.mCenter);

    Matrix34f model = *mModel * mtx;
    getDrawMgr_()->drawQuadImpl(mDrawContext, model, arg.mColor0, arg.mColor1);
}

// NON_MATCHING: the generated operations are identical; only instruction scheduling and
// register allocation of the inlined Matrix34 multiply differ.
void PrimitiveDrawer::drawWireCube(const CubeArg& arg)
{
    Matrix34f mtx;
    mtx.makeST(arg.mSize, arg.mCenter);

    Matrix34f model = *mModel * mtx;
    getDrawMgr_()->drawWireCubeImpl(mDrawContext, model, arg.mColor0, arg.mColor1);
}

// NON_MATCHING: the generated operations are identical; only instruction scheduling and
// register allocation of the inlined Matrix34 multiply differ.
void PrimitiveDrawer::drawLine(const Vector3f& begin, const Vector3f& end, const Color4f& color0,
                               const Color4f& color1)
{
    Vector3f dir = end - begin;
    f32 length = dir.length();
    dir.normalize();

    Quatf rot;
    rot.makeVectorRotation(Vector3f(1.0f, 0.0f, 0.0f), dir);

    Matrix34f mtx;
    mtx.makeSQT(Vector3f(length, 1.0f, 1.0f), rot, begin + (end - begin) * 0.5f);

    Matrix34f model = *mModel * mtx;
    getDrawMgr_()->drawLineImpl(mDrawContext, model, color0, color1);
}

void PrimitiveDrawer::drawLine(const Vector3f& begin, const Vector3f& end, const Color4f& color)
{
    drawLine(begin, end, color, color);
}

// NON_MATCHING: the generated operations are identical; only instruction scheduling and
// register allocation of the inlined Matrix34 multiply differ.
void PrimitiveDrawer::drawSphere4x8(const Vector3f& pos, f32 radius, const Color4f& color0,
                                    const Color4f& color1)
{
    Matrix34f mtx;
    mtx.makeST(Vector3f(radius * 2.0f, radius * 2.0f, radius * 2.0f), pos);

    Matrix34f model = *mModel * mtx;
    getDrawMgr_()->drawSphere4x8Impl(mDrawContext, model, color0, color1);
}

// NON_MATCHING: the generated operations are identical; only instruction scheduling and
// register allocation of the inlined Matrix34 multiply differ.
void PrimitiveDrawer::drawSphere4x8(const Vector3f& pos, f32 radius, const Color4f& color)
{
    drawSphere4x8(pos, radius, color, color);
}

void PrimitiveDrawer::drawSphere8x16(const Vector3f& pos, f32 radius, const Color4f& color0,
                                     const Color4f& color1)
{
    Matrix34f mtx;
    mtx.makeST(Vector3f(radius * 2.0f, radius * 2.0f, radius * 2.0f), pos);

    Matrix34f model = *mModel * mtx;
    getDrawMgr_()->drawSphere8x16Impl(mDrawContext, model, color0, color1);
}

// NON_MATCHING: the generated operations are identical; only instruction scheduling and
// register allocation of the inlined Matrix34 multiply differ.
void PrimitiveDrawer::drawSphere8x16(const Vector3f& pos, f32 radius, const Color4f& color)
{
    drawSphere8x16(pos, radius, color, color);
}

void PrimitiveDrawer::drawCylinder16(const Vector3f& pos, f32 radius, f32 height,
                                     const Color4f& color0, const Color4f& color1)
{
    Matrix34f mtx;
    mtx.makeST(Vector3f(radius * 2.0f, height, radius * 2.0f), pos);

    Matrix34f model = *mModel * mtx;
    getDrawMgr_()->drawCylinder16Impl(mDrawContext, model, color0, color1);
}

void PrimitiveDrawer::drawCylinder16(const Vector3f& pos, f32 radius, f32 height,
                                     const Color4f& color)
{
    drawCylinder16(pos, radius, height, color, color);
}

void PrimitiveDrawer::drawCylinder32(const Vector3f& pos, f32 radius, f32 height,
                                     const Color4f& color0, const Color4f& color1)
{
    Matrix34f mtx;
    mtx.makeST(Vector3f(radius * 2.0f, height, radius * 2.0f), pos);

    Matrix34f model = *mModel * mtx;
    getDrawMgr_()->drawCylinder32Impl(mDrawContext, model, color0, color1);
}

// NON_MATCHING: the generated operations are identical; only instruction scheduling and
// register allocation of the inlined Matrix34 multiply differ.
void PrimitiveDrawer::drawCylinder32(const Vector3f& pos, f32 radius, f32 height,
                                     const Color4f& color)
{
    drawCylinder32(pos, radius, height, color, color);
}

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

}  // namespace sead
