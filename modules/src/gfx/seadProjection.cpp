#include <gfx/seadProjection.h>

#include <gfx/seadCamera.h>
#include <gfx/seadViewport.h>
#include <math/seadMathCalcCommon.h>

namespace sead
{
Projection::Projection()
{
    mDevicePosture = Graphics::sDefaultDevicePosture;
    mDeviceZScale = Graphics::sDefaultDeviceZScale;
    mDeviceZOffset = Graphics::sDefaultDeviceZOffset;
}

void Projection::updateAttributesForDirectProjection() {}

// NON_MATCHING: the compiler reloads the projection rows instead of reusing the registers loaded
// by the matrix copy, which changes the instruction selection; the computed matrices are
// identical.
void Projection::doUpdateDeviceMatrix(Matrix44f* mtx, const Matrix44f& proj_mtx,
                                      Graphics::DevicePosture posture) const
{
    *mtx = proj_mtx;

    switch (posture)
    {
    case Graphics::cDevicePosture_RotateRight:
        mtx->setRow(0, proj_mtx.getRow(1));
        mtx->setRow(1, -proj_mtx.getRow(0));
        break;
    case Graphics::cDevicePosture_RotateLeft:
        mtx->setRow(0, -proj_mtx.getRow(1));
        mtx->setRow(1, proj_mtx.getRow(0));
        break;
    case Graphics::cDevicePosture_RotateHalfAround:
        mtx->setRow(0, -proj_mtx.getRow(0));
        mtx->setRow(1, -proj_mtx.getRow(1));
        break;
    case Graphics::cDevicePosture_FlipX:
        mtx->setRow(0, -proj_mtx.getRow(0));
        break;
    case Graphics::cDevicePosture_FlipY:
        mtx->setRow(1, -proj_mtx.getRow(1));
        break;
    default:
        break;
    }

    mtx->m[2][0] = mtx->m[2][0] * mDeviceZScale;
    mtx->m[2][1] = mtx->m[2][1] * mDeviceZScale;
    mtx->m[2][2] = (mtx->m[2][2] + mtx->m[3][2] * mDeviceZOffset) * mDeviceZScale;
    mtx->m[2][3] = mtx->m[2][3] * mDeviceZScale + mtx->m[3][3] * mDeviceZOffset;
}

const Matrix44f& Projection::getProjectionMatrix() const
{
    updateMatrixImpl_();
    return mMatrix;
}

void Projection::updateMatrixImpl_() const
{
    if (mDirty)
    {
        doUpdateMatrix(const_cast<Matrix44f*>(&mMatrix));
        mDirty = false;
        mDeviceDirty = true;
    }

    if (mDeviceDirty)
    {
        doUpdateDeviceMatrix(const_cast<Matrix44f*>(&mDeviceMatrix), mMatrix, mDevicePosture);
        mDeviceDirty = false;
    }
}

Matrix44f* Projection::getProjectionMatrixMutable()
{
    updateMatrixImpl_();
    return &mMatrix;
}

const Matrix44f& Projection::getDeviceProjectionMatrix() const
{
    updateMatrixImpl_();
    return mDeviceMatrix;
}

void Projection::cameraPosToScreenPos(Vector3f* screen_pos, const Vector3f& camera_pos) const
{
    screen_pos->setMul(getProjectionMatrix(), camera_pos);
}

void Projection::screenPosToCameraPos(Vector3f* camera_pos, const Vector3f& screen_pos) const
{
    doScreenPosToCameraPosTo(camera_pos, screen_pos);
}

void Projection::screenPosToCameraPos(Vector3f* camera_pos, const Vector2f& screen_pos) const
{
    screenPosToCameraPos(camera_pos, {screen_pos.x, screen_pos.y, 0.0f});
}

void Projection::project(Vector2f* dst, const Vector3f& camera_pos, const Viewport& viewport) const
{
    Vector3f screen_pos;
    cameraPosToScreenPos(&screen_pos, camera_pos);
    viewport.project(dst, screen_pos);
}

void Projection::unproject(Vector3f* world_pos, const Vector3f& screen_pos,
                           const Camera& camera) const
{
    Vector3f camera_pos;
    screenPosToCameraPos(&camera_pos, screen_pos);
    camera.cameraPosToWorldPosByMatrix(world_pos, camera_pos);
}

void Projection::unprojectRay(Ray<Vector3f>* dst, const Vector3f& screen_pos,
                              const Camera& camera) const
{
    Vector3f camera_pos;
    screenPosToCameraPos(&camera_pos, screen_pos);
    camera.unprojectRayByMatrix(dst, camera_pos);
}

// NON_MATCHING: the two adjacent bool member initialisers are combined into a single halfword
// store instead of two separate byte stores; there is no semantic difference.
FrustumProjection::FrustumProjection(f32 near, f32 far, f32 top, f32 bottom, f32 left, f32 right)
    : mNear(near), mFar(far), mTop(top), mBottom(bottom), mLeft(left), mRight(right)
{
}

FrustumProjection::~FrustumProjection() = default;

f32 FrustumProjection::getNear() const
{
    return mNear;
}

f32 FrustumProjection::getFar() const
{
    return mFar;
}

f32 FrustumProjection::getFovy() const
{
    return 2 * MathCalcCommon<f32>::atan2((mTop - mBottom) * 0.5f, getNear());
}

f32 FrustumProjection::getAspect() const
{
    return (mRight - mLeft) / (mTop - mBottom);
}

// NON_MATCHING: the division operands are assigned to different registers; there is no semantic
// difference.
void FrustumProjection::getOffset(Vector2f* offset) const
{
    offset->x = (mRight + mLeft) * 0.5f / (mRight - mLeft);
    offset->y = (mTop + mBottom) * 0.5f / (mTop - mBottom);
}

u32 FrustumProjection::getProjectionType() const
{
    return 0;
}

// NON_MATCHING: the compiler evaluates the negated perspective terms by dividing the negated
// numerator instead of taking the reciprocal first and negating the product; only the instruction
// selection differs, the resulting matrix is identical.
void FrustumProjection::doUpdateMatrix(Matrix44f* mtx) const
{
    f32 rl = mRight - mLeft;
    f32 tb = mTop - mBottom;

    mtx->m[0][0] = 2 * mNear / rl;
    mtx->m[0][1] = 0;
    mtx->m[0][2] = (mRight + mLeft) / rl;
    mtx->m[0][3] = 0;

    mtx->m[1][0] = 0;
    mtx->m[1][1] = 2 * mNear / tb;
    mtx->m[1][2] = (mTop + mBottom) / tb;
    mtx->m[1][3] = 0;

    mtx->m[2][0] = 0;
    mtx->m[2][1] = 0;
    mtx->m[2][2] = -(mFar + mNear) / (mFar - mNear);
    mtx->m[2][3] = -(2 * mFar * mNear) / (mFar - mNear);

    mtx->m[3][0] = 0;
    mtx->m[3][1] = 0;
    mtx->m[3][2] = -1;
    mtx->m[3][3] = 0;
}

// NON_MATCHING: the addends of the screen-position expressions are accumulated in the opposite
// order; only instruction scheduling differs, the computed position is identical.
void FrustumProjection::doScreenPosToCameraPosTo(Vector3f* cameraPos,
                                                 const Vector3f& screenPos) const
{
    cameraPos->x = (mRight + mLeft) * 0.5f + (mRight - mLeft) * screenPos.x * 0.5f;
    cameraPos->y = (mTop + mBottom) * 0.5f + (mTop - mBottom) * screenPos.y * 0.5f;
    cameraPos->z = -mNear;
}

}  // namespace sead
