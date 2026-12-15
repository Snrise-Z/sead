#pragma once

#include <basis/seadTypes.h>
#include <math/seadMatrix.h>
#include <nn/util/util_MathTypes.h>
#include <prim/seadSafeString.h>

namespace sead
{
namespace ptcl
{
/// Interface through which the particle system enumerates the models and bones that the game
/// exposes to it.
///
/// The Get* methods are the API the particle system uses.  They forward to the get* methods,
/// which the game implements: GetModelCount etc. convert the string and matrix types the API
/// works with into the ones the game uses.  This mirrors how gsys::ParticleMgr implements the
/// interface by overriding the get* methods.
class IPtclModelEnumerator
{
public:
    virtual ~IPtclModelEnumerator() = default;

    virtual u32 GetModelCount() const;
    virtual const char* GetModelName(s32 index) const;
    virtual u32 GetBoneCount(const char* model_name) const;
    virtual const char* GetBoneName(const char* model_name, s32 index) const;
    virtual void GetBoneMatrix(nn::util::neon::MatrixRowMajor4x3fType* mtx, const char* model_name,
                               s32 index) const;
    virtual void GetModelRootMatrix(nn::util::neon::MatrixRowMajor4x3fType* mtx,
                                    const char* model_name) const;

private:
    // The API is const because enumerating does not modify the enumerator, but the game's
    // implementations are not, so the Get* methods cast the constness away.
    virtual u32 getNumModel() = 0;
    virtual SafeString getModelName(s32 index) = 0;
    virtual u32 getNumBone(const SafeString& model_name) = 0;
    virtual SafeString getBoneName(const SafeString& model_name, s32 index) = 0;
    virtual void getBoneMtx(Matrix34f* mtx, const SafeString& model_name, s32 index) = 0;
    virtual void getModelRootMtx(Matrix34f* mtx, const SafeString& model_name) = 0;
};

}  // namespace ptcl
}  // namespace sead
