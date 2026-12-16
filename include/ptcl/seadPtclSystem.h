#pragma once

#include <basis/seadTypes.h>
#include <cstddef>
#include <math/seadMatrix.h>
#include <nn/gfx/gfx_Types.h>
#include <nn/vfx/vfx_System.h>
#include <thread/seadCriticalSection.h>

#include "ptcl/seadPtclEditorInterface.h"
#include "ptcl/seadPtclHeap.h"

namespace sead
{
namespace ptcl
{
class Config;
class EmitterSet;

/// The per-frame emitter and particle statistics are members of the SDK's nn::vfx::System base;
/// this alias names the type that holds them.
using PtclSystemStatistics = nn::vfx::System;

class PtclSystem : public nn::vfx::System
{
public:
    PtclSystem(const Config& config);
    ~PtclSystem() override;

    void beginRender(nn::gfx::CommandBuffer* command_buffer, const Matrix44f& view_matrix,
                     const Matrix34f& model_matrix, const Vector3f& position, f32 f0, f32 f1,
                     f32 f2);

    /// The statistics are members of the nn::vfx::System base, so this just exposes the base.
    PtclSystemStatistics& getStatistics() { return *this; }
    const PtclSystemStatistics& getStatistics() const { return *this; }

private:
    // Storage between the SDK system base and mTick so that the members below keep their real
    // offsets.
    u8 _1708[0x17b0 - 0x1708];

    u64 mTick;             // 0x17b0
    u8 mConfigCopy[0x90];  // 0x17b8 (nn::vfx::Config)

public:
    // Heaps for the SDK particle data; mHeaps[2] is cached by xlink2 for its debug output.
    Heap mHeaps[5];  // 0x1848

private:
    void* mModelBuffer;                    // 0x1898
    u64 _18a0;                             // 0x18a0
    PtclEditorInterface mEditorInterface;  // 0x18a8

public:
    // Cached by xlink2 for its debug output.
    u32 mDebugState[10];  // 0x2910

private:
    u64 _2938;  // 0x2938
    u64 _2940;  // 0x2940
    u32 _2948;  // 0x2948
    u8 _294c[0x2950 - 0x294c];
    CriticalSection mCriticalSection;  // 0x2950
};
}  // namespace ptcl
}  // namespace sead
