#include <ptcl/seadIPtclModelEnumerator.h>

#include <cstring>

namespace sead
{
namespace ptcl
{
u32 IPtclModelEnumerator::GetModelCount() const
{
    return const_cast<IPtclModelEnumerator*>(this)->getNumModel();
}

const char* IPtclModelEnumerator::GetModelName(s32 index) const
{
    return const_cast<IPtclModelEnumerator*>(this)->getModelName(index).cstr();
}

u32 IPtclModelEnumerator::GetBoneCount(const char* model_name) const
{
    return const_cast<IPtclModelEnumerator*>(this)->getNumBone(SafeString(model_name));
}

const char* IPtclModelEnumerator::GetBoneName(const char* model_name, s32 index) const
{
    return const_cast<IPtclModelEnumerator*>(this)
        ->getBoneName(SafeString(model_name), index)
        .cstr();
}

void IPtclModelEnumerator::GetBoneMatrix(nn::util::neon::MatrixRowMajor4x3fType* mtx,
                                         const char* model_name, s32 index) const
{
    Matrix34f bone_mtx;
    const_cast<IPtclModelEnumerator*>(this)->getBoneMtx(&bone_mtx, SafeString(model_name), index);
    memcpy(mtx, &bone_mtx, sizeof(bone_mtx));
}

void IPtclModelEnumerator::GetModelRootMatrix(nn::util::neon::MatrixRowMajor4x3fType* mtx,
                                              const char* model_name) const
{
    Matrix34f root_mtx;
    const_cast<IPtclModelEnumerator*>(this)->getModelRootMtx(&root_mtx, SafeString(model_name));
    memcpy(mtx, &root_mtx, sizeof(root_mtx));
}

}  // namespace ptcl
}  // namespace sead
