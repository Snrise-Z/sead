#include "gfx/seadCamera.h"
#include "basis/seadRawPrint.h"
#include "gfx/seadProjection.h"

namespace sead
{
Camera::~Camera() = default;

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
