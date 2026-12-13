#include <gfx/seadProjection.h>

#include <gfx/seadCamera.h>
#include <gfx/seadViewport.h>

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

}  // namespace sead
