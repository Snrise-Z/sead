#include <gfx/nin/seadGraphicsNvn.h>

#include <basis/seadNew.h>
#include <gfx/detail/gfx_NvnHelper.h>
#include <nn/os.h>
#include <nvn/nvn_FuncPtrInline.h>

namespace sead
{
// Tick recorded when the graphics device is initialised.
u64 sInitializeTick;

GraphicsNvn::GraphicsNvn(const CreateArg& arg)
    : mNvnDevice(arg.mNvnDevice), mQueue(nullptr), mDefaultCommandBuffer(nullptr), mDevice(nullptr),
      mDisplayBuffer(nullptr), mTextureSamplerID(0), mVBlankWaitInterval(0), mNextSamplerId(0),
      mNextTextureId(0), mTextureCount(arg.mTextureCount), mSamplerCount(0x1000),
      mDebugCallbackDelegate(this, &GraphicsNvn::defaultNvnDebugCallback_),
      mDebugCallback(&mDebugCallbackDelegate), _200(false),
      mEnableDeferredFinalizes(arg.mEnableDeferredFinalizes),
      mEnableDebugLayer(arg.mEnableDebugLayer)
{
    nvnDeviceSetWindowOriginMode(mNvnDevice, NVN_WINDOW_ORIGIN_MODE_UPPER_LEFT);
}

GraphicsNvn::~GraphicsNvn() = default;

void GraphicsNvn::defaultNvnDebugCallback_(const NvnDebugCallbackParam&) {}

void GraphicsNvn::initializeDrawLockContext(Heap* heap)
{
    Graphics::initializeDrawLockContext(heap);
}

// NON_MATCHING: identical logic; only the register allocation of the commutative multiplies
// used to size the sampler/texture pools differs.
void GraphicsNvn::initializeImpl(Heap* heap)
{
    mDevice = static_cast<nn::gfx::Device*>(
        new (heap) nn::gfx::detail::DeviceImpl<nn::gfx::ApiVariationNvn8>());

    mDevice->ToData()->pNvnDevice = mNvnDevice;
    mDevice->ToData()->state =
        nn::gfx::DeviceImplData<nn::gfx::ApiVariationNvn8>::State_Initialized;
    mDevice->ToData()->supportedFeatures = nn::gfx::detail::Nvn::GetDeviceFeature(mNvnDevice);

    s32 textureDescriptorSize;
    s32 samplerDescriptorSize;
    s32 reservedTextureDescriptors;
    s32 reservedSamplerDescriptors;
    nvnDeviceGetInteger(mNvnDevice, NVN_DEVICE_INFO_TEXTURE_DESCRIPTOR_SIZE,
                        &textureDescriptorSize);
    nvnDeviceGetInteger(mNvnDevice, NVN_DEVICE_INFO_SAMPLER_DESCRIPTOR_SIZE,
                        &samplerDescriptorSize);
    nvnDeviceGetInteger(mNvnDevice, NVN_DEVICE_INFO_RESERVED_TEXTURE_DESCRIPTORS,
                        &reservedTextureDescriptors);
    nvnDeviceGetInteger(mNvnDevice, NVN_DEVICE_INFO_RESERVED_SAMPLER_DESCRIPTORS,
                        &reservedSamplerDescriptors);

    mMemoryPool = new (heap) NVNmemoryPool;

    const u32 size = textureDescriptorSize * mTextureCount + samplerDescriptorSize * mSamplerCount;
    const u32 storageSize = (size + 0xFFF) & ~0xFFF;

    {
        NVNmemoryPoolBuilder poolBuilder;
        nvnMemoryPoolBuilderSetDefaults(&poolBuilder);
        nvnMemoryPoolBuilderSetDevice(&poolBuilder, mNvnDevice);
        nvnMemoryPoolBuilderSetFlags(&poolBuilder, NVN_MEMORY_POOL_FLAGS_CPU_UNCACHED |
                                                       NVN_MEMORY_POOL_FLAGS_GPU_CACHED);

        void* storage = new (heap, 0x1000) u8[storageSize];
        nvnMemoryPoolBuilderSetStorage(&poolBuilder, storage, storageSize);
        nvnMemoryPoolInitialize(mMemoryPool, &poolBuilder);
    }

    nvnSamplerPoolInitialize(&mSamplerPool, mMemoryPool, 0, mSamplerCount);
    nvnTexturePoolInitialize(&mTexturePool, mMemoryPool,
                             static_cast<s64>(samplerDescriptorSize) * mSamplerCount,
                             mTextureCount);

    mNextSamplerId = reservedSamplerDescriptors;
    mNextTextureId = reservedTextureDescriptors;

    sInitializeTick = nn::os::GetSystemTick().GetInt64Value();

    {
        NVNsamplerBuilder samplerBuilder;
        nvnSamplerBuilderSetDefaults(&samplerBuilder);
        nvnSamplerBuilderSetMinMagFilter(&samplerBuilder, NVN_MIN_FILTER_LINEAR_MIPMAP_NEAREST,
                                         NVN_MAG_FILTER_LINEAR);
        nvnSamplerBuilderSetDevice(&samplerBuilder, mNvnDevice);
        nvnSamplerInitialize(&mDefaultSampler, &samplerBuilder);
    }

    mCriticalSection3.lock();
    mTextureSamplerID = mNextSamplerId.increment();
    nvnSamplerPoolRegisterSampler(&mSamplerPool, mTextureSamplerID, &mDefaultSampler);
    mCriticalSection3.unlock();
}

s32 GraphicsNvn::getNewSamplerId()
{
    return mNextSamplerId.increment();
}

s32 GraphicsNvn::getNewTextureId()
{
    return mNextTextureId.increment();
}

void GraphicsNvn::registerQueue(NVNqueue* queue)
{
    mQueue = queue;
}

void GraphicsNvn::registerDefaultCommandBuffer(NVNcommandBuffer* commandBuffer)
{
    mDefaultCommandBuffer = commandBuffer;
}

void GraphicsNvn::registerDisplayBufferNvn(DisplayBufferNvn* displayBuffer)
{
    mDisplayBuffer = displayBuffer;
}

void GraphicsNvn::applyDeferredFinalizes()
{
    if (mEnableDeferredFinalizes)
        nvnDeviceApplyDeferredFinalizes(mNvnDevice, 5);
}

void GraphicsNvn::nvnDebugCallback(NVNdebugCallbackSource source, NVNdebugCallbackType type, s32 id,
                                   NVNdebugCallbackSeverity severity, const char* message, void*)
{
    GraphicsNvn* instance = GraphicsNvn::instance();
    if (instance)
    {
        NvnDebugCallbackParam param = {source, type, id, severity, message};
        if (instance->mDebugCallback)
            instance->mDebugCallback->invoke(param);
    }
}

u64 GraphicsNvn::convertGPUTimeStampToSystemTick(const NVNcounterData* counterData)
{
    u64 nanoseconds =
        nvnDeviceGetTimestampInNanoseconds(GraphicsNvn::instance()->getNvnDevice(), counterData);
    return nn::os::ConvertToTick(nn::TimeSpan::FromNanoSeconds(nanoseconds)).GetInt64Value();
}

s32 GraphicsNvn::convertNvnDebugLevel(u32 level)
{
    switch (level)
    {
    case 0:
        return 32;
    case 1:
        return 64;
    case 2:
        return 1;
    case 3:
        return 4;
    case 4:
        return 16;
    default:
        return 32;
    }
}

void GraphicsNvn::setViewportImpl(f32, f32, f32, f32) {}

void GraphicsNvn::setScissorImpl(f32, f32, f32, f32) {}

void GraphicsNvn::setDepthTestEnableImpl(bool) {}

void GraphicsNvn::setDepthWriteEnableImpl(bool) {}

void GraphicsNvn::setDepthFuncImpl(Graphics::DepthFunc) {}

bool GraphicsNvn::setVBlankWaitIntervalImpl(u32 interval)
{
    mVBlankWaitInterval = interval;
    return true;
}

void GraphicsNvn::setCullingModeImpl(Graphics::CullingMode) {}

void GraphicsNvn::setBlendEnableImpl(bool) {}

void GraphicsNvn::setBlendEnableMRTImpl(u32, bool) {}

void GraphicsNvn::setBlendFactorImpl(Graphics::BlendFactor, Graphics::BlendFactor,
                                     Graphics::BlendFactor, Graphics::BlendFactor)
{
}

void GraphicsNvn::setBlendFactorMRTImpl(u32, Graphics::BlendFactor, Graphics::BlendFactor,
                                        Graphics::BlendFactor, Graphics::BlendFactor)
{
}

void GraphicsNvn::setBlendEquationImpl(Graphics::BlendEquation, Graphics::BlendEquation) {}

void GraphicsNvn::setBlendEquationMRTImpl(u32, Graphics::BlendEquation, Graphics::BlendEquation) {}

void GraphicsNvn::setBlendConstantColorImpl(sead::Color4f const&) {}

void GraphicsNvn::waitForVBlankImpl() {}

void GraphicsNvn::setColorMaskImpl(bool, bool, bool, bool) {}

void GraphicsNvn::setColorMaskMRTImpl(u32, bool, bool, bool, bool) {}

void GraphicsNvn::setAlphaTestEnableImpl(bool) {}

void GraphicsNvn::setAlphaTestFuncImpl(Graphics::AlphaFunc, f32) {}

void GraphicsNvn::setStencilTestEnableImpl(bool) {}

void GraphicsNvn::setStencilTestFuncImpl(Graphics::StencilFunc, s32, u32) {}

void GraphicsNvn::setStencilTestOpImpl(Graphics::StencilOp, Graphics::StencilOp,
                                       Graphics::StencilOp)
{
}

void GraphicsNvn::setPolygonModeImpl(Graphics::PolygonMode, Graphics::PolygonMode) {}

void GraphicsNvn::setPolygonOffsetEnableImpl(bool, bool, bool) {}

}  // namespace sead
