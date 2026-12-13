#include <prim/seadDelegate.h>

#include <devenv/seadExceptionHandler.h>
#include <devenv/seadGameConfig.h>
#include <devenv/seadPrintConfig.h>
#include <framework/nx/seadGameFrameworkNx.h>
#include <framework/seadTaskBase.h>
#include <framework/seadTaskMgr.h>
#include <math/seadVector.h>
#include <prim/seadDelegateEventSlot.h>
#include <prim/seadSafeString.h>

namespace sead
{
class FaderTaskBase;
class Task;
}  // namespace sead

namespace gsys
{
class SystemTask;
}  // namespace gsys

namespace ksys
{
class OverlayArenaSystemS2;
class TaskRemoveCallbackContext;
}  // namespace ksys

namespace ksys::act
{
class ActorSystem;
class EventTag;
}  // namespace ksys::act

namespace ksys::map
{
class ActorPreLoadMgr;
}  // namespace ksys::map

namespace ksys::phys
{
class RigidBody;
}  // namespace ksys::phys

namespace uking
{
class SaveSystem;
}  // namespace uking

namespace uking::ai
{
class HiddenKorokRoot;
}  // namespace uking::ai

namespace uking::behavior
{
class AirWallMaterialSpecify;
class CastleBarrierCollisionSpecify;
}  // namespace uking::behavior

namespace uking::ui
{
class MainStaminaGaugePart;
class PictureLoader;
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

// Remaining delegate instantiations present in the original binary but whose users have not been
// decompiled yet. The delegate type does not influence the generated code, only the return type
// does, so representative instantiations are enough for these.
template class Delegate2R<TaskMgr, Thread*, s64, bool>;
template class Delegate2R<TaskMgr, Thread*, s64, void*>;
template class Delegate2R<GameFrameworkNx, Thread*, s64, void*>;
template class Delegate2R<TaskMgr, Thread*, s64, Vector3f>;
template class Delegate2R<GameFrameworkNx, Thread*, s64, Vector3f>;
template class Delegate2R<GameConfig, SafeStringBase<char>&, GameConfig::ParamValueType&, Vector3f>;

template class Delegate2RFunc<Thread*, s64, bool>;
template class Delegate2RFunc<void*, void*, bool>;

// The classes that own the following delegates (SaveSystem, the stamina gauge parts) are still
// being decompiled, so the instantiations they would normally produce are forced here instead.
PrintConfig::PrintEvent PrintConfig::sPrintEvent{};
IDelegate1<const PrintConfig::PrintEventArg&>* PrintConfig::sFinalCallback = nullptr;

template class DelegateEvent<TaskBase*>;
template class DelegateR<uking::SaveSystem, bool>;
template class DelegateR<uking::SaveSystem, const SafeStringBase<char>&>;
template class DelegateR<uking::ui::MainStaminaGaugePart, bool>;
template class DelegateR<uking::ui::StaminaGaugePart, bool>;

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

// The exception handler dispatches exception information through a delegate event; the handler
// itself is not decompiled yet either.
template class DelegateEvent<const ExceptionHandler::Information&>;
}  // namespace sead
