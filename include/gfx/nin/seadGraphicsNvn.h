#pragma once

#include <gfx/seadColor.h>
#include <gfx/seadGraphics.h>
#include <nn/gfx/gfx_Device.h>
#include <prim/seadDelegate.h>
#include <thread/seadAtomic.h>
#include <thread/seadCriticalSection.h>
#include "nvn/nvn.h"

namespace sead
{
class DisplayBufferNvn;

class GraphicsNvn : public Graphics
{
public:
    struct CreateArg
    {
        NVNdevice* mNvnDevice;          // 0x00
        u32 mTextureCount;              // 0x08
        bool mEnableDeferredFinalizes;  // 0x0c
        bool mEnableDebugLayer;         // 0x0d
    };

    struct NvnDebugCallbackParam
    {
        NVNdebugCallbackSource source;      // 0x00
        NVNdebugCallbackType type;          // 0x04
        s32 id;                             // 0x08
        NVNdebugCallbackSeverity severity;  // 0x0c
        const char* message;                // 0x10
    };

    GraphicsNvn(const CreateArg& arg);
    ~GraphicsNvn() override;

    void initializeDrawLockContext(Heap*) override;
    void initializeImpl(Heap*) override;

    s32 getNewSamplerId();
    s32 getNewTextureId();

    void setDisplayBufferWindowCrop(s32, s32, s32, s32);
    void getDisplayBufferWindowCrop(s32*, s32*, s32*, s32*) const;

    void registerQueue(NVNqueue*);
    void registerDefaultCommandBuffer(NVNcommandBuffer*);
    void registerDisplayBufferNvn(DisplayBufferNvn*);
    void applyDeferredFinalizes();

    static void nvnDebugCallback(NVNdebugCallbackSource, NVNdebugCallbackType, s32,
                                 NVNdebugCallbackSeverity, const char*, void*);

    static u64 convertGPUTimeStampToSystemTick(const NVNcounterData*);
    static s32 convertNvnDebugLevel(u32);

    void setViewportImpl(f32, f32, f32, f32) override;
    void setScissorImpl(f32, f32, f32, f32) override;
    void setDepthTestEnableImpl(bool) override;
    void setDepthWriteEnableImpl(bool) override;
    void setDepthFuncImpl(Graphics::DepthFunc) override;
    bool setVBlankWaitIntervalImpl(u32) override;
    void setCullingModeImpl(Graphics::CullingMode) override;
    void setBlendEnableImpl(bool) override;
    void setBlendEnableMRTImpl(u32, bool) override;
    void setBlendFactorImpl(Graphics::BlendFactor, Graphics::BlendFactor, Graphics::BlendFactor,
                            Graphics::BlendFactor) override;
    void setBlendFactorMRTImpl(u32, Graphics::BlendFactor, Graphics::BlendFactor,
                               Graphics::BlendFactor, Graphics::BlendFactor) override;
    void setBlendEquationImpl(Graphics::BlendEquation, Graphics::BlendEquation) override;
    void setBlendEquationMRTImpl(u32, Graphics::BlendEquation, Graphics::BlendEquation) override;
    void setBlendConstantColorImpl(sead::Color4f const&) override;
    void waitForVBlankImpl() override;
    void setColorMaskImpl(bool, bool, bool, bool) override;
    void setColorMaskMRTImpl(u32, bool, bool, bool, bool) override;
    void setAlphaTestEnableImpl(bool) override;
    void setAlphaTestFuncImpl(Graphics::AlphaFunc, f32) override;
    void setStencilTestEnableImpl(bool) override;
    void setStencilTestFuncImpl(Graphics::StencilFunc, s32, u32) override;
    void setStencilTestOpImpl(Graphics::StencilOp, Graphics::StencilOp,
                              Graphics::StencilOp) override;
    void setPolygonModeImpl(Graphics::PolygonMode, Graphics::PolygonMode) override;
    void setPolygonOffsetEnableImpl(bool, bool, bool) override;

    NVNdevice* getNvnDevice() const { return mNvnDevice; }

    nn::gfx::Device* getDevice() const { return mDevice; }

    NVNtexturePool* getTexturePool() { return &mTexturePool; }

    s32 getTextureSamplerID() const { return mTextureSamplerID; }

    CriticalSection* getCriticalSection1() { return &mCriticalSection1; }
    CriticalSection* getCriticalSection2() { return &mCriticalSection2; }

    static GraphicsNvn* instance() { return static_cast<GraphicsNvn*>(Graphics::instance()); }

private:
    void defaultNvnDebugCallback_(const NvnDebugCallbackParam&);

    NVNdevice* mNvnDevice;                                                        // 0x30
    NVNqueue* mQueue;                                                             // 0x38
    NVNcommandBuffer* mDefaultCommandBuffer;                                      // 0x40
    nn::gfx::Device* mDevice;                                                     // 0x48
    DisplayBufferNvn* mDisplayBuffer;                                             // 0x50
    NVNtexturePool mTexturePool;                                                  // 0x58
    NVNsamplerPool mSamplerPool;                                                  // 0x78
    NVNsampler mDefaultSampler;                                                   // 0x98
    void* _C8;                                                                    // 0xc8
    void* _D0;                                                                    // 0xd0
    void* _D8;                                                                    // 0xd8
    void* _E0;                                                                    // 0xe0
    void* _E8;                                                                    // 0xe8
    void* _F0;                                                                    // 0xf0
    s32 mTextureSamplerID;                                                        // 0xf8
    s32 mVBlankWaitInterval;                                                      // 0xfc
    NVNmemoryPool* mMemoryPool;                                                   // 0x100
    Atomic<s32> mNextSamplerId;                                                   // 0x108
    Atomic<s32> mNextTextureId;                                                   // 0x10c
    s32 mTextureCount;                                                            // 0x110
    s32 mSamplerCount;                                                            // 0x114
    CriticalSection mCriticalSection1;                                            // 0x118
    CriticalSection mCriticalSection2;                                            // 0x158
    CriticalSection mCriticalSection3;                                            // 0x198
    Delegate1<GraphicsNvn, const NvnDebugCallbackParam&> mDebugCallbackDelegate;  // 0x1d8
    IDelegate1<const NvnDebugCallbackParam&>* mDebugCallback;                     // 0x1f8
    bool _200;                                                                    // 0x200
    bool mEnableDeferredFinalizes;                                                // 0x201
    bool mEnableDebugLayer;                                                       // 0x202
};
static_assert(sizeof(GraphicsNvn) == 0x208);

}  // namespace sead
