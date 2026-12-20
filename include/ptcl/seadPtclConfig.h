#pragma once

#include <basis/seadTypes.h>
#include <heap/seadHeap.h>
#include <nn/vfx/vfx_Config.h>

namespace sead
{
namespace ptcl
{
/// The configuration of the game's particle system.
///
/// The SDK only reads the fields of the nn::vfx::Config base; everything from 0x58 on is sead's:
/// the heaps the system allocates its buffers from and the emitter group settings of the game.
class Config : public nn::vfx::Config
{
public:
    /// The heaps the particle system allocates its work buffers from.  The first heap is also the
    /// one the model buffer is allocated from; the last two are optional and may be null.
    sead::Heap* mHeaps[5] = {};  // 0x58

    /// The number of emitter groups the system keeps emitter sets for.
    s32 mEmitterGroupCount = 4;  // 0x80

    /// Values the game's configuration stores; no decompiled code reads them yet.
    u8 _84[4] = {7, 9, 7, 5};  // 0x84
    u8 _88 = 0x12;             // 0x88
};
}  // namespace ptcl
}  // namespace sead
