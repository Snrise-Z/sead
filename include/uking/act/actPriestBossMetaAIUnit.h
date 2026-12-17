#pragma once

#include <container/seadRingBuffer.h>
#include <math/seadMatrix.h>
#include <math/seadVector.h>
#include <prim/seadBitFlag.h>
#include <prim/seadEnum.h>
#include <prim/seadSafeString.h>
#include "Game/Actor/actAITreeVariableBase.h"
#include "Game/Actor/actActorInstParams.h"
#include "KingSystem/ActorSystem/actBaseProcLink.h"
#include "KingSystem/Utils/Types.h"

namespace sead
{
class Heap;
}

namespace ksys::act
{
class Actor;
class ActorLinkConstDataAccess;

namespace ai
{
class RootAi;
}  // namespace ai
}  // namespace ksys::act

namespace uking::ai
{
class PriestBoss;
}

namespace uking::act
{

class PriestBossMetaAIUnit;

/// Searches an AI tree for the Priest Boss node that owns `unit`.
uking::ai::PriestBoss* findPriestBossAiInTree(PriestBossMetaAIUnit* unit,
                                              ksys::act::ai::RootAi* root_ai);

class PriestBossMetaAIUnit : public uking::AITreeVariableBase
{
    SEAD_RTTI_OVERRIDE(PriestBossMetaAIUnit, AITreeVariableBase)
public:
    /// Data needed to spawn the Priest Boss's parts.
    struct PartsActorCreateArg
    {
        sead::Vector3f pos;                     // 0x00
        ksys::act::Actor* actor = nullptr;      // 0x10
        const sead::SafeString* equip_item1{};  // 0x18
        const sead::SafeString* equip_item2{};  // 0x20
        const sead::SafeString* actor_name{};   // 0x28
    };
    KSYS_CHECK_SIZE_NX150(PartsActorCreateArg, 0x30);

    /// The bits of the unit's state flag word that are named so far, in bit order. The word also
    /// uses bits 11 and 15, which PriestBossMetaAIRoot::notifyUnitAndEntriesOnPlayerValueChange
    /// sets from the player value and from a player vtable call; those are not modelled as
    /// enumerators yet. Bit 2 is not referenced by any decompiled code, so it is kept as Unused
    /// to keep the following enumerators on their original bit numbers.
    ///
    /// The names are derived from the code that touches the word: the sync/normal-mode switch
    /// (IsSyncMode), the entry actor damage handling (IsCloneDamaged), the clone attack selection
    /// (IsCloneAttackEnabled), the clone spawn state (IsClonesSpawned),
    /// PriestBossMetaAIUnit::setBattleArea (HasBattleArea), the boss battle room rotation receiver
    /// and the stage rotation selector (IsBossBattleRoomRotating), the bait item search
    /// (HasBaitItem), and the banana mode message receiver, whose command 0, 1 and 2 map to
    /// IsBananaModeRequested, IsBananaModeStarted and IsBananaMode. IsBananaMode gates the banana
    /// mode AI (tryChangeToBananaMode enters "バナナモード" while it is set and
    /// PriestBossCloneBananaMode::calc_ changes to "解除" while it is clear). IsClonesSpawned is
    /// tested by the clone spawn action's canFinish(), which may not finish while the boss's
    /// clones are spawned.
    SEAD_ENUM(Flag, IsSyncMode, IsCloneDamaged, Unused, IsCloneAttackEnabled, IsClonesSpawned,
              HasBattleArea, IsBossBattleRoomRotating, HasBaitItem, IsBananaMode,
              IsBananaModeStarted, IsBananaModeRequested)
    static_assert(Flag::IsClonesSpawned == 4);

    ~PriestBossMetaAIUnit() override;

    bool createPartsActors(sead::Heap* heap, const PartsActorCreateArg& arg);

    /// Acquires the unit's main actor into the given accessor.
    bool acquireActor(ksys::act::ActorLinkConstDataAccess* accessor);

    /// Acquires the entry actor with the given index into the given accessor.
    bool acquireEntryActor(s32 index, ksys::act::ActorLinkConstDataAccess* accessor);

    /// Warps the entry actor with the given index to `pos`.
    void warpSleepingEntryActorToPos(s32 index, const sead::Vector3f* pos);

    /// Warps the entry actor with the given index to `mtx`.
    void warpSleepingEntryActorToMtx(s32 index, const sead::Matrix34f* mtx);

    /// Returns the index of the entry actor that `link` refers to, or -1 if there is none.
    s32 findEntryIndexByLink(const ksys::act::BaseProcLink& link) const;

    /// Records a pair of entry actor indices for the current attack.
    void pushEntryIndexPair(s32 index_a, s32 index_b);

    /// Resets the entry actors' state.
    void resetEntryState();

private:
    struct EntryActor
    {
        u32 type = 0;                             // 0x00
        uking::act::ActorInstParams inst_params;  // 0x08
        ksys::act::BaseProcLink base_proc_link;   // 0xe0
    };
    KSYS_CHECK_SIZE_NX150(EntryActor, 0xf0);

    static constexpr s32 cNumEntries = 33;

    s32 mNumEntries = 0;                     // 0x08
    u8 _0c[0x10 - 0x0c];                     // 0x0c
    EntryActor* mEntries = nullptr;          // 0x10
    ksys::act::BaseProcLink mMainActorLink;  // 0x18

public:
    /// Link to the actor the banana mode targets (the "TargetActor" of its child params).
    ksys::act::BaseProcLink mTargetActorLink;  // 0x28

private:
    u8 _38[0x3c - 0x38];  // 0x38

public:
    /// Index of the Priest Boss phase that is currently active (0 = first, 3 = fourth).
    s32 mPhase = 0;  // 0x3c

private:
    u8 _40[0x78 - 0x40];  // 0x40

public:
    /// Flags controlling the unit's state.
    sead::BitFlag<u32> mFlags{};  // 0x78

private:
    u8 _7c[0x2b0 - 0x7c];                   // 0x7c
    sead::FixedSafeString<128> mArrowName;  // 0x2b0
    u8 _348[0x350 - 0x348];                 // 0x348
    u64 _350 = 0;                           // 0x350
    u32 _358 = 0;                           // 0x358
    u8 _35c[0x3e0 - 0x35c];                 // 0x35c
    u64 _3e0 = 0;                           // 0x3e0
    u32 _3e8 = 0;                           // 0x3e8
    u8 _3ec[0x3f0 - 0x3ec];                 // 0x3ec

public:
    /// Ring buffer of packed pairs of entry actor indices (see pushEntryIndexPair).
    sead::RingBuffer<u64> mEntryIndexPairs;  // 0x3f0

private:
    u8 _408[0x438 - 0x408];             // 0x408
    f32 mGiantImpulseThresholdLv2 = 0;  // 0x438
    f32 mGiantImpulseDamageLv2 = 0;     // 0x43c
    f32 mGiantImpulseDamageLv3 = 0;     // 0x440
    u8 _444[0x448 - 0x444];             // 0x444
};
KSYS_CHECK_SIZE_NX150(PriestBossMetaAIUnit, 0x448);

}  // namespace uking::act
