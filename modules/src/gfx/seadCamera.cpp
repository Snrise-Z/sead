#include "gfx/seadCamera.h"
#include <math/seadRay.h>
#include "basis/seadRawPrint.h"
#include "gfx/seadProjection.h"

namespace sead
{
Camera::~Camera() = default;

void Camera::getWorldPosByMatrix(Vector3f* dst) const
{
    dst->set(-mMatrix.m[0][0] * mMatrix.m[0][3] - mMatrix.m[1][0] * mMatrix.m[1][3] -
                 mMatrix.m[2][0] * mMatrix.m[2][3],
             -mMatrix.m[0][1] * mMatrix.m[0][3] - mMatrix.m[1][1] * mMatrix.m[1][3] -
                 mMatrix.m[2][1] * mMatrix.m[2][3],
             -mMatrix.m[0][2] * mMatrix.m[0][3] - mMatrix.m[1][2] * mMatrix.m[1][3] -
                 mMatrix.m[2][2] * mMatrix.m[2][3]);
}

void Camera::getLookVectorByMatrix(Vector3f* dst) const
{
    dst->set(mMatrix.m[2][0], mMatrix.m[2][1], mMatrix.m[2][2]);
}

void Camera::getRightVectorByMatrix(Vector3f* dst) const
{
    dst->set(mMatrix.m[0][0], mMatrix.m[0][1], mMatrix.m[0][2]);
}

void Camera::getUpVectorByMatrix(Vector3f* dst) const
{
    dst->set(mMatrix.m[1][0], mMatrix.m[1][1], mMatrix.m[1][2]);
}

void Camera::worldPosToCameraPosByMatrix(Vector3f* dst, const Vector3f& world_pos) const
{
    dst->setMul(mMatrix, world_pos);
}

// NON_MATCHING: the original computes the rotation terms before the world position terms and
// keeps them in different registers; the arithmetic order of each component is identical.
void Camera::cameraPosToWorldPosByMatrix(Vector3f* dst, const Vector3f& camera_pos) const
{
    const Vector3f right(mMatrix.m[0][0], mMatrix.m[0][1], mMatrix.m[0][2]);
    const Vector3f up(mMatrix.m[1][0], mMatrix.m[1][1], mMatrix.m[1][2]);
    const Vector3f look(mMatrix.m[2][0], mMatrix.m[2][1], mMatrix.m[2][2]);

    Vector3f world_pos;
    getWorldPosByMatrix(&world_pos);
    dst->set(world_pos + up * camera_pos.y + look * camera_pos.z + right * camera_pos.x);
}

void Camera::projectByMatrix(Vector2f* dst, const Vector3f& world_pos, const Projection& projection,
                             const Viewport& viewport) const
{
    Vector3f camera_pos;
    worldPosToCameraPosByMatrix(&camera_pos, world_pos);
    projection.project(dst, camera_pos, viewport);
}

// NON_MATCHING: register allocation and instruction scheduling in the direction computation and
// normalization differ; the arithmetic order of each component is identical.
void Camera::unprojectRayByMatrix(Ray<Vector3f>* dst, const Vector3f& camera_pos) const
{
    const Vector3f right(mMatrix.m[0][0], mMatrix.m[0][1], mMatrix.m[0][2]);
    const Vector3f up(mMatrix.m[1][0], mMatrix.m[1][1], mMatrix.m[1][2]);
    const Vector3f look(mMatrix.m[2][0], mMatrix.m[2][1], mMatrix.m[2][2]);
    Vector3f direction = up * camera_pos.y + look * camera_pos.z + right * camera_pos.x;
    direction.normalize();

    getWorldPosByMatrix(&dst->mOrigin);
    dst->mDirection = direction;
}

LookAtCamera::~LookAtCamera() = default;

LookAtCamera::LookAtCamera(const Vector3f& pos, const Vector3f& at, const Vector3f& up)
    : mPos(pos), mAt(at), mUp(up)
{
    SEAD_ASSERT(mPos != mAt);
    mUp.normalize();
}

void LookAtCamera::doUpdateMatrix(Matrix34f* dst) const
{
    if (mPos == mAt)
        return;

    // The view matrix is the inverse of the camera's transform. Its rows are the camera's right,
    // up and back axes; the back axis points from the target towards the eye. The translation is
    // the projection of the eye position onto each axis, negated.
    Vector3f back = mPos;
    back -= mAt;
    back.normalize();

    Vector3f right = mUp.cross(back);
    right.normalize();

    Vector3f up = back.cross(right);

    const f32 right_dot = right.dot(mPos);
    const f32 up_dot = up.dot(mPos);
    const f32 back_dot = back.dot(mPos);

    dst->m[0][0] = right.x;
    dst->m[0][1] = right.y;
    dst->m[0][2] = right.z;
    dst->m[0][3] = -right_dot;

    dst->m[1][0] = up.x;
    dst->m[1][1] = up.y;
    dst->m[1][2] = up.z;
    dst->m[1][3] = -up_dot;

    dst->m[2][0] = back.x;
    dst->m[2][1] = back.y;
    dst->m[2][2] = back.z;
    dst->m[2][3] = -back_dot;
}

OrthoCamera::~OrthoCamera() = default;

// NON_MATCHING: the compiler schedules the member stores and the vtable store in a different
// order (a couple of the zero stores are merged differently); the values written are identical.
OrthoCamera::OrthoCamera()
{
    mPos = Vector3f(0.0f, 0.0f, 1.0f);
    mAt = Vector3f(0.0f, 0.0f, 0.0f);
    mUp = Vector3f(0.0f, 1.0f, 0.0f);
}

OrthoCamera::OrthoCamera(const OrthoProjection& projection)
    : LookAtCamera(Vector3f((projection.mLeft + projection.mRight) * 0.5f,
                            (projection.mTop + projection.mBottom) * 0.5f, projection.getNear()),
                   Vector3f((projection.mLeft + projection.mRight) * 0.5f,
                            (projection.mTop + projection.mBottom) * 0.5f,
                            projection.getNear() - 1.0f),
                   Vector3f(0.0f, 1.0f, 0.0f))
{
}

void OrthoCamera::setByOrthoProjection(const OrthoProjection& projection)
{
    setPos(Vector3f((projection.mLeft + projection.mRight) * 0.5f,
                    (projection.mTop + projection.mBottom) * 0.5f, projection.getNear()));
    setAt(Vector3f((projection.mLeft + projection.mRight) * 0.5f,
                   (projection.mTop + projection.mBottom) * 0.5f, projection.getNear() - 1.0f));
    setUp(Vector3f(0.0f, 1.0f, 0.0f));
}

DirectCamera::~DirectCamera() = default;

}  // namespace sead
