#include <container/seadSafeArray.h>
#include <framework/seadMethodTree.h>
#include <prim/seadSafeString.h>

#include <common/aglDisplayList.h>
#include <detail/aglUniformBlock.h>
#include "Game/Actor/AI/aiMessageSenderPriestBossIronBallCtrl.h"
#include "Game/Actor/AI/aiStalGiantEnemyRoot.h"
#include "Game/StasisMgr.h"
#include "KingSystem/ActorSystem/actBaseProcLink.h"
#include "KingSystem/Graphics/aglTextureSampler.h"
#include "Lp/Utl/QueryInfoBuffer.h"

namespace sead
{
// This translation unit exists only to force the emission of SafeArray special members whose only
// instantiations live in game code that has not been decompiled yet. The original binary contains
// them because the game classes that own these arrays construct and destroy them.
//
// The function must not be optimized: otherwise the optimiser inlines the special members into it
// and never emits them out of line. optnone keeps the calls, which forces the definitions to be
// emitted; the emitted definitions themselves are still optimized normally.
__attribute__((optnone)) void forceSafeArrayInstantiation()
{
    [[maybe_unused]] SafeArray<FixedSafeString<64>, 15> safeArray15;
    [[maybe_unused]] SafeArray<FixedSafeString<64>, 17> safeArray17;

    // NON_MATCHING: the stores of the inlined MethodTreeNode default constructor (mPauseFlag,
    // mPauseEventDelegate and mUserID) are scheduled differently from the original; the
    // construction and the resulting objects are identical.
    [[maybe_unused]] SafeArray<MethodTreeNode, 6> safeArrayMethodTreeNode;

    [[maybe_unused]] SafeArray<Lp::Utl::QueryInfoBuffer, 20> safeArrayQueryInfoBuffer;

    // NON_MATCHING: codegen-only difference - this compiler build unrolls the element-construction
    // loop differently from the original; the construction and the resulting objects are identical.
    [[maybe_unused]] SafeArray<agl::DisplayList, 116> safeArrayDisplayList;

    [[maybe_unused]] SafeArray<agl::TextureSampler, 8> safeArrayTextureSampler8;
    [[maybe_unused]] SafeArray<agl::TextureSampler, 9> safeArrayTextureSampler9;
    [[maybe_unused]] SafeArray<agl::UniformBlock, 19> safeArrayUniformBlock19;
    [[maybe_unused]] SafeArray<agl::UniformBlock, 29> safeArrayUniformBlock29;
    [[maybe_unused]] SafeArray<ksys::act::BaseProcLink, 20> safeArrayBaseProcLink20;
    [[maybe_unused]] SafeArray<ksys::act::BaseProcLink, 24> safeArrayBaseProcLink24;

    // Owned by game classes (PriestBossIronBallRoot, StasisMgr, StalGiantEnemyRoot) that are not
    // decompiled yet.
    [[maybe_unused]] SafeArray<uking::ai::MessageSenderPriestBossIronBallCtrl, 8>
        safeArrayIronBallCtrl;
    [[maybe_unused]] SafeArray<uking::StasisMgr::TargetEntry, 16> safeArrayTargetEntry;
    [[maybe_unused]] SafeArray<uking::ai::StalGiantEnemyRoot::HookBoneLink, 3>
        safeArrayHookBoneLink;
}
}  // namespace sead
