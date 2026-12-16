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
