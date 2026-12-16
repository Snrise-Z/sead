#include <prim/seadDelegate.h>

#include <common/aglDrawContext.h>
#include <container/seadStrTreeMap.h>
#include <devenv/seadExceptionHandler.h>
#include <devenv/seadGameConfig.h>
#include <devenv/seadPrintConfig.h>
#include <driver/aglNVNMgr.h>
#include <framework/nx/seadGameFrameworkNx.h>
#include <framework/seadInfLoopChecker.h>
#include <framework/seadTaskBase.h>
#include <framework/seadTaskMgr.h>
#include <gfx/nin/seadGraphicsNvn.h>
#include <gsys/gsysModelNW.h>
#include <gsys/gsysModelProceduralShape.h>
#include <gsys/gsysModelScene.h>
#include <gsys/gsysModelSceneEnv.h>
#include <gsys/gsysModelSceneGI.h>
#include <gsys/gsysModelScenePfx.h>
#include <gsys/gsysShaderContext.h>
#include <math/seadVector.h>
#include <prim/seadDelegateEventSlot.h>
#include <prim/seadSafeString.h>

#include "Game/Actor/AI/behaviorSetReceivedImpulseRate.h"
#include "KingSystem/GameData/gdtManager.h"
#include "KingSystem/Graphics/aglDepthShadow.h"
#include "KingSystem/Graphics/aglLightPrePass.h"
#include "KingSystem/Graphics/aglPlanarReflection.h"
#include "KingSystem/Graphics/aglSSSSS.h"
#include "KingSystem/Graphics/gsysLayer3D.h"
#include "KingSystem/Resource/resResourceGameSaveData.h"
#include "KingSystem/Resource/resTextureHandleMgr.h"
#include "KingSystem/World/worldTimeMgr.h"

namespace sead
{
class FaderTaskBase;
class Task;
}  // namespace sead

namespace al
{
class ActorResource;
}  // namespace al

namespace agl::lyr
{
class RenderInfo;
}  // namespace agl::lyr

namespace gsys
{
class ModelDrawObj;
class ModelSceneShadow;
class ModelUnit;
class ModelUnitCallbackArg;
class SystemTask;
}  // namespace gsys

namespace ksys
{
class Graphics;
class ModelPicker;
class OverlayArenaSystem;
class OverlayArenaSystemS2;
class TaskRemoveCallbackContext;
}  // namespace ksys

namespace ksys::frm
{
class MCMgr;
}  // namespace ksys::frm

namespace ksys::act
{
class ActorLinkConstDataAccess;
class ActorSystem;
class BaseProc;
class BaseProcCreateTask;
class EventTag;
class NearestActorByUniqueNameSearch;
}  // namespace ksys::act

namespace ksys::gdt
{
class SaveMgr;
}  // namespace ksys::gdt

namespace ksys::gfx
{
class MassRenderer;
class System;
}  // namespace ksys::gfx

namespace ksys::snd
{
class PlantSoundPointGrid;
class ResourceManager;
class SoundAttenuationMgr;
}  // namespace ksys::snd

namespace ksys::map
{
class ActorPreLoadMgr;
class PlacementMgr;
}  // namespace ksys::map

namespace ksys::phys
{
class RigidBody;
}  // namespace ksys::phys

namespace ksys::snd
{
class BattleBgmGroup;
class Bgm;
}  // namespace ksys::snd

namespace ksys::tera
{
class Scene;
}  // namespace ksys::tera

namespace ksys::xlink
{
class System;
}  // namespace ksys::xlink

namespace ksys::vlt
{
class CameraMgrTask;
class LayerHandle;
template <typename T>
class NodeMap;
}  // namespace ksys::vlt

namespace uking
{
class GameSceneTaskMgr;
class GzipDecompressJob;
class PosTrackerUploadScheduler;
class SaveDeleteJob;
class SaveSystem;
class SaveTransferArchiveJob;
class StageSelect;
class TerrainPatchPool;
class Title;
}  // namespace uking

namespace uking::action
{
class AreaActorObserveByGroup;
}  // namespace uking::action

namespace uking::act
{
class PlayerRagdollPhysics;
class PreyNavCostModifier;
}  // namespace uking::act

namespace uking::ai
{
class ClusterRenderCheckTag;
class HiddenKorokRoot;
}  // namespace uking::ai

namespace uking::behavior
{
class AirWallMaterialSpecify;
class CastleBarrierCollisionSpecify;
}  // namespace uking::behavior

namespace uking::frm
{
class LayerFactory;
class RootTask;
}  // namespace uking::frm

namespace uking::ui
{
class MainStaminaGaugePart;
class PauseQuest_00;
class PictureLoader;
class ScreenPauseMenuInfo;
class ScreenSaveTransferWindow;
class ScreenShopInfo;
class StaminaGaugePart;
}  // namespace uking::ui

// The delegate member functions are defined in the header and are therefore only emitted when a
// translation unit instantiates the delegate and does not inline every use. The framework classes
// below construct delegate threads / configuration callbacks; instantiate the delegates they use so
// that the (original) out-of-line copies are always available in the library.
namespace sead
{
// Delegates used by the task manager and the game framework to drive their threads.
template class Delegate2<GameFrameworkNx, Thread*, s64>;
template class Delegate2<TaskMgr, Thread*, s64>;

// Delegates used while walking the configuration map.
template class Delegate2<GameConfig, SafeStringBase<char>&, GameConfig::ParamValueType&>;

// The delegate built by ForkDisableContact::disableContacts to filter a body's linked rigid
// bodies: it decides per body whether the contact should be disabled, so both of its arguments are
// RigidBody pointers. disableContacts is not decompiled yet, so the delegate it would instantiate
// is forced here instead.
template class Delegate2RFunc<ksys::phys::RigidBody*, ksys::phys::RigidBody*, bool>;

// Delegates owned by the layer factory, the pause menu and the terrain scene, none of which are
// decompiled yet. Only the return type affects the generated code, so the argument types that
// cannot be recovered from the delegate's interface are representative.
template class Delegate2R<uking::frm::LayerFactory, void*, void*, void*>;
template class Delegate2R<uking::ui::PauseQuest_00, void*, void*, void*>;
// The root task installs a callback that allocates a LookAtCamera holder. The class that owns the
// callback is only forward-declared here, so the instantiation forces the out-of-line copy into the
// library.
template class Delegate2R<uking::frm::RootTask, void*, void*, void*>;
// The pause menu and shop info screens build delegates around a null callback; the classes are not
// decompiled yet, so representative pointer arguments are used (they do not affect the generated
// code) and the return type is bool as recovered from the original.
template class Delegate2R<uking::ui::ScreenPauseMenuInfo, void*, void*, bool>;
template class Delegate2R<uking::ui::ScreenShopInfo, void*, void*, bool>;
template class Delegate2R<ksys::tera::Scene, Thread*, s64, Vector3f>;
template class Delegate2R<ksys::tera::Scene, void*, void*, Vector3f>;
template class Delegate2R<ksys::tera::Scene, SafeStringBase<char>&, GameConfig::ParamValueType&,
                          Vector3f>;
template class Delegate2R<ksys::tera::Scene, s32, s32, Vector3f>;
// The terrain scene's draw-pass-noop callback; its argument types cannot be recovered yet, so a
// representative pair is used (it does not affect the generated code).
template class Delegate2R<ksys::tera::Scene, s32, void*, Vector3f>;

// The function delegate whose user is not decompiled yet; instantiating it forces its out-of-line
// clone into the library.
template class Delegate2RFunc<float, float, u16>;

// Delegates that are constructed locally by game functions which are not decompiled yet, so the
// instantiations they would normally produce are forced here instead. The arguments of a
// void-returning delegate do not affect the generated code, so the ones that cannot be recovered
// from the delegate's interface are representative.
template class Delegate2<uking::TerrainPatchPool, void*, void*>;

// The delegate thread that download_InputingPasswordRun starts; its argument types are known from
// the DelegateThread interface it is passed to.
template class Delegate2<uking::ui::ScreenSaveTransferWindow, Thread*, s64>;

// The classes that own the following delegates (SaveSystem, the stamina gauge parts) are still
// being decompiled, so the instantiations they would normally produce are forced here instead.
template class DelegateEvent<TaskBase*>;
template class DelegateR<uking::SaveSystem, bool>;
template class DelegateR<uking::SaveSystem, const SafeStringBase<char>&>;
template class DelegateR<uking::ui::MainStaminaGaugePart, bool>;
template class DelegateR<uking::ui::StaminaGaugePart, bool>;

// Delegates constructed by classes that are still being decompiled (graphics, actors, saving), so
// the instantiations they would normally produce are forced here instead.
template class Delegate1<const gsys::ModelSceneShadow, const agl::sdw::DepthShadow::CallbackArg&>;
template class Delegate1<const gsys::SystemTask, const agl::lyr::RenderInfo&>;
template class Delegate1<FaderTaskBase, TaskBase*>;
template class Delegate1<GraphicsNvn, const GraphicsNvn::NvnDebugCallbackParam&>;

// Rendering callbacks of the graphics driver and the model scenes. The owning classes are not
// decompiled far enough to instantiate the delegates themselves, so their out-of-line copies are
// forced here instead.
template class Delegate1<agl::driver::NVNMgr, const GraphicsNvn::NvnDebugCallbackParam&>;
template class Delegate1<const gsys::Layer3D, const agl::lyr::RenderInfo&>;
template class Delegate1<const gsys::ModelScene, const agl::lght::PlanarReflection::CallbackArg&>;
template class Delegate1<const gsys::ModelSceneGI, const agl::lght::LightPrePass::CallbackArg&>;
template class Delegate1<const gsys::ModelSceneGI, const agl::lght::SSSSS::CallbackArg&>;
template class Delegate1<StrTreeMap<128, al::ActorResource*>, TreeMapNode<SafeString>*>;
template class Delegate1<StrTreeMap<64, GameConfig::ParamValueType>::ForEachConstContext<Delegate2<
                             GameConfig, SafeStringBase<char>&, GameConfig::ParamValueType&>>,
                         TreeMapNode<SafeString>*>;
template class Delegate1<uking::SaveSystem, ksys::gdt::Manager::ResetEvent*>;
template class Delegate1<uking::SaveSystem, const ksys::world::TimeMgr::NewDayEvent&>;

// Callback delegates owned by the graphics/framework classes that are not decompiled yet. Only the
// argument type matters for the out-of-line interface copies that the original emits.
template class Delegate1<gsys::ModelDrawObj, const gsys::ModelUnitCallbackArg&>;
template class Delegate1<gsys::ShaderContext, const gsys::ShaderContext::CallbackArg&>;
template class Delegate1<ksys::snd::BattleBgmGroup, ksys::snd::Bgm*>;

// Instances of these delegates are members of game classes that are not decompiled yet, so their
// out-of-line copies would not be emitted otherwise.
template class Delegate<Task>;
template class Delegate<FaderTaskBase>;
template class Delegate<gsys::SystemTask>;
template class Delegate<ksys::act::EventTag>;
template class Delegate<uking::ai::HiddenKorokRoot>;
template class Delegate<uking::behavior::AirWallMaterialSpecify>;

// Collision setup delegates and the task/callback delegates owned by game classes that are only
// forward-declared here; the instantiation forces their out-of-line copies into the library.
template class Delegate1<uking::behavior::CastleBarrierCollisionSpecify, ksys::phys::RigidBody*>;
template class Delegate1<uking::ui::PictureLoader, const ksys::TaskRemoveCallbackContext&>;
template class Delegate1R<ksys::OverlayArenaSystemS2, void*, bool>;
template class Delegate1R<uking::ui::PictureLoader, void*, bool>;
template class Delegate1R<ksys::map::ActorPreLoadMgr, void*, bool>;
template class Delegate1R<ksys::act::ActorSystem, void*, bool>;

// PlacementMgr's two invokers were compiled to two identical out-of-line copies of the same
// Delegate1R instantiation; C++ only produces one per type, so a second (code-equivalent)
// instantiation is forced for the other copy. The argument of a bool-returning delegate does not
// affect the generated invoke/clone code.
template class Delegate1R<ksys::map::PlacementMgr, ksys::act::BaseProcCreateTask*, bool>;

// Delegates owned by classes that are not decompiled yet, or whose constructors/call sites are not
// compiled yet, so their out-of-line copies would otherwise not be emitted. The argument type does
// not affect the generated invoke/clone code, so a representative pointer is used where the bound
// function's signature cannot be recovered; the return type is known to be bool from the generated
// code.
template class Delegate1R<ksys::snd::PlantSoundPointGrid, void*, bool>;
template class Delegate1R<ksys::snd::ResourceManager, void*, bool>;
template class Delegate1R<ksys::tera::Scene, void*, bool>;
template class Delegate1R<uking::PosTrackerUploadScheduler, void*, bool>;
template class Delegate1R<uking::ui::ScreenSaveTransferWindow, void*, bool>;

// Predicate delegates that the area observation action and the cluster render check build locally;
// instantiate them so their out-of-line interface copies are emitted.
template class Delegate1R<uking::action::AreaActorObserveByGroup,
                          ksys::act::ActorLinkConstDataAccess*, bool>;
template class Delegate1R<uking::ai::ClusterRenderCheckTag, const gsys::ModelUnitCallbackArg&,
                          bool>;

// ScreenSaveTransferWindow owns four delegates that each bind the run method of a different job
// object; because the job objects have distinct types, the original emits four separate
// out-of-line copies even though the generated invoke/clone code is identical. One of them (the
// save-transfer-extract job) is covered by the ScreenSaveTransferWindow instantiation above; the
// other three job classes are not decompiled yet, so their names follow the game's job functions.
template class Delegate1R<uking::SaveTransferArchiveJob, void*, bool>;
template class Delegate1R<uking::GzipDecompressJob, void*, bool>;
template class Delegate1R<uking::SaveDeleteJob, void*, bool>;

// Delegates owned by framework/task-manager classes that are not decompiled far enough to
// instantiate them themselves, so their out-of-line copies would not be emitted otherwise. The
// argument type does not affect the generated invoke/clone code, so a representative pointer is
// used where the bound function's signature cannot be recovered; the return type is known to be
// bool from the generated code.
template class Delegate1R<ksys::frm::MCMgr, void*, bool>;
template class Delegate1R<ksys::OverlayArenaSystem, void*, bool>;
template class Delegate1R<uking::GameSceneTaskMgr, void*, bool>;

// ModelPicker's two model-unit callbacks were compiled to two identical out-of-line copies of the
// same Delegate1R instantiation; C++ only produces one per type, so a second (code-equivalent)
// instantiation is forced for the other copy. Only the callback signature affects the generated
// invoke/clone code, so the second owner is representative.
template class Delegate1R<ksys::ModelPicker, const gsys::ModelUnitCallbackArg&, bool>;
template class Delegate1R<gsys::ModelUnit, const gsys::ModelUnitCallbackArg&, bool>;

// Delegates that a class binds to one of its own methods; the owning classes are only
// forward-declared here, so the instantiation forces their out-of-line copies into the library.
template class Delegate1R<ksys::res::TextureHandleMgr::TaskRequest, void*, bool>;
template class Delegate1R<ksys::xlink::System, void*, bool>;
template class Delegate1R<uking::act::PlayerRagdollPhysics, void*, bool>;

// Model-unit callbacks that are built while the actor is updated; the classes that own the bound
// methods are not decompiled yet, so representative owners are used. Only the callback signature,
// which is known from the generated code, affects the out-of-line copies.
template class Delegate1R<gsys::ModelDrawObj, const gsys::ModelUnitCallbackArg&, bool>;
template class Delegate1R<gsys::ShaderContext, const gsys::ModelUnitCallbackArg&, bool>;

// Delegates built by the title screen, the prey navigation-cost modifier, the nearest-actor
// searches and the Volante node map, none of which are decompiled yet.
template class Delegate1<uking::Title, s32>;
// The album screen builds a callback delegate whose owning class is not decompiled yet; the
// argument of a void-returning delegate does not affect the generated code, so a representative
// screen owner and pointer argument are used for the second out-of-line copy of the delegate.
template class Delegate1<uking::ui::ScreenSaveTransferWindow, void*>;
template class Delegate1<uking::act::PreyNavCostModifier, ksys::gdt::Manager::ReinitEvent*>;
template class Delegate1<ksys::act::NearestActorByUniqueNameSearch, ksys::act::BaseProc*>;
template class Delegate1<ksys::vlt::NodeMap<ksys::vlt::LayerHandle>,
                         sead::TreeMapNode<sead::SafeStringBase<char>>*>;
template class Delegate1<ksys::vlt::NodeMap<ksys::vlt::CameraMgrTask>,
                         sead::TreeMapNode<sead::SafeStringBase<char>>*>;

// The exception handler dispatches exception information through a delegate event; the handler
// itself is not decompiled yet either.
template class DelegateEvent<const ExceptionHandler::Information&>;

// Delegates that game functions which are not decompiled yet construct, or that the original
// explicitly instantiated. Their out-of-line copies would not be emitted otherwise.
template class Delegate1<uking::frm::RootTask, const InfLoopChecker::InfLoopParam&>;
template class Delegate1<ksys::gdt::SaveMgr, const ksys::res::GameSaveData::Flag&>;
// The exact argument types of these two callbacks cannot be recovered yet (their classes are not
// decompiled), so representative pointers are used; the argument of a void-returning delegate does
// not affect the generated code.
template class Delegate1<uking::behavior::SetReceivedImpulseRate, void*>;
template class Delegate1<ksys::snd::SoundAttenuationMgr, void*>;
// The screen-shot callback installed by Graphics::init on the graphics system; its argument is a
// file name.
template class Delegate1<ksys::gfx::System, const SafeStringBase<char>&>;
// The model callback that the graphics code installs; the class that owns the callback is still
// being decompiled, so the instantiation is forced here instead.
template class Delegate1<ksys::gfx::MassRenderer, const gsys::ModelUnitCallbackArg&>;
// A graphics callback whose enclosing class is not decompiled yet; the argument of a void-returning
// delegate does not affect the generated code, so a representative pointer is used.
template class Delegate1<ksys::Graphics, void*>;

// Delegates whose owning game classes are not decompiled yet, so the out-of-line copies of their
// interface's clone and isNoDummy would not be emitted otherwise. The argument of a void-returning
// delegate does not affect the generated code.
template class IDelegate1<const agl::lght::PlanarReflection::CallbackArg&>;
template class IDelegate1<const agl::lght::SSSSS::CallbackArg&>;
template class IDelegate1<gsys::ModelNW::BoneCallbackArg*>;
template class IDelegate1<const gsys::ModelProceduralShape::ResetArg&>;
template class IDelegate1<const gsys::ModelSceneEnv::ApplyCallbackArg&>;
template class IDelegate1<gsys::ModelSceneGI::CalcLightPrePassCallbackArg&>;

// Type-erased delegates whose owning game classes are not decompiled yet, so the out-of-line copies
// of their unbind dummy would not be emitted otherwise. The argument of a void-returning delegate
// does not affect the generated code.
template class AnyDelegate1<gsys::ModelNW::BoneCallbackArg*>;
template class AnyDelegate1<const gsys::ModelProceduralShape::Arg&>;
template class AnyDelegate1<const gsys::ModelProceduralShape::ResetArg&>;
template class AnyDelegate1<gsys::ModelSceneGI::CalcLightPrePassCallbackArg&>;
template class AnyDelegate1<const gsys::ShaderContext::CallbackArg&>;
template class AnyDelegate2<agl::DrawContext*, const gsys::ModelScenePfx::HDRComposeReplacerArg&>;
// The Volante node map is not decompiled far enough to instantiate its type-erased layer callback
// itself, so the out-of-line copies of the unbind dummy are forced here instead.
template class AnyDelegate1<ksys::vlt::LayerHandle*>;
}  // namespace sead
