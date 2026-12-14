#include "devenv/seadGameConfig.h"
#include "container/seadStrTreeMap.h"
#include "container/seadTreeMap.h"
#include "filedevice/seadFileDevice.h"
#include "filedevice/seadFileDeviceMgr.h"
#include "prim/seadDelegate.h"

namespace sead
{
SEAD_SINGLETON_DISPOSER_IMPL(GameConfig)

const SafeString GameConfig::cNodeName = "sead::GameConfig";

void GameConfig::FileWriteCallback::save()
{
    // FIXME
    // Do not remove FileHandle. While this may appear to be useless, it has the effect of forcing
    // FileHandle's vtable to be placed in this translation unit, which inhibits undesirable
    // inlining.
    FileHandle handle;
    FileDeviceMgr::instance()->tryOpen(&handle, "dummy", FileDevice::cFileOpenFlag_WriteOnly, 0);
}

// The parameter map traversal is normally instantiated by GameConfig::writeStream.
using ConfigParamContext = StrTreeMap<64, GameConfig::ParamValueType>::ForEachConstContext<
    Delegate2<GameConfig, SafeStringBase<char>&, GameConfig::ParamValueType&>>;
using ConfigParamDelegate = Delegate1<ConfigParamContext, TreeMapNode<SafeStringBase<char>>*>;
// GameConfig::writeStream stores &ForEachConstContext::call in its delegate, so instantiating the
// traversal alone is not enough to emit the callback.
template void ConfigParamContext::call(TreeMapNode<SafeStringBase<char>>* node);
template void TreeMapImpl<SafeStringBase<char>>::forEach<ConfigParamDelegate>(
    TreeMapNode<SafeStringBase<char>>* node, const ConfigParamDelegate& fun);
}  // namespace sead
