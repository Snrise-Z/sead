#include <container/seadBuffer.h>

#include <postfx/aglBloomParameter.h>

#include "KingSystem/Graphics/aglFxDecalDrawer.h"
#include "KingSystem/Graphics/aglFxOccludedEffectMgr.h"
#include "KingSystem/Graphics/aglFxOcclusionRenderer.h"
#include "KingSystem/Graphics/aglFxRadialBlur.h"
#include "KingSystem/Graphics/aglLightPrePass.h"
#include "KingSystem/Graphics/aglPlanarReflection.h"

namespace sead
{
// This translation unit forces the emission of Buffer special members whose only instantiations
// live in game code that has not been decompiled yet.
template void Buffer<agl::pfx::BloomParameter>::freeBuffer();
template bool Buffer<agl::fx::DecalDrawer::Context>::tryAllocBuffer(s32, Heap*, s32);
template bool Buffer<agl::fx::OccludedEffectMgr::Resource::ResTexInfo>::tryAllocBuffer(s32, Heap*,
                                                                                       s32);
// NON_MATCHING: the original builds the identity matrix from column constants, this build loads
// the four columns from the sead::Vector4f unit-vector constants.
template bool Buffer<agl::fx::OcclusionRenderer::Context>::tryAllocBuffer(s32, Heap*, s32);
template bool Buffer<agl::fx::RadialBlur::Context>::tryAllocBuffer(s32, Heap*, s32);
// NON_MATCHING: the two default colours are stored as pairs of 32-bit values in the original and
// as single 64-bit values here, and the bound box constants are materialised in a different order;
// the same values are written to the same offsets.
template bool Buffer<agl::lght::LightPrePass::ProjLight>::tryAllocBuffer(s32, Heap*, s32);
template bool Buffer<agl::lght::PlanarReflection::Context>::tryAllocBuffer(s32, Heap*, s32);
}  // namespace sead
