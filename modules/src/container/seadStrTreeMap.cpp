#include <container/seadStrTreeMap.h>

#include <debug/seadDebugMenu.h>
#include <math/seadVector.h>

#include "KingSystem/System/UI/ui2dTextureInfo.h"
#include "KingSystem/Volante/vltLayerHandle.h"

namespace sead
{
// The game instantiates these maps in translation units that have not been decompiled yet, so the
// out-of-line copies of the members the original binary emits are requested here.
template class StrTreeMap<32, bool>;
template class StrTreeMap<32, ksys::vlt::LayerHandle*>;
template class StrTreeMap<32, Vector3<float>>;
template class StrTreeMap<64, long>;
template class StrTreeMap<64, nn::ui2d::TextureInfo*>;
template class StrTreeMap<256, DebugMenuPageBase*>;
}  // namespace sead
