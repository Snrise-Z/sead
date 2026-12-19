#include "gfx/nvn/seadDebugFontMgrNvn.h"
#include "filedevice/seadFileDevice.h"
#include "filedevice/seadFileDeviceMgr.h"
#include "gfx/nin/seadGraphicsNvn.h"
#include "gfx/seadGraphics.h"
#include "nn/os.h"
#include "nvn/nvn.h"
#include "nvn/nvn_FuncPtrInline.h"

namespace sead
{
SEAD_SINGLETON_DISPOSER_IMPL(DebugFontMgrJis1Nvn)
DebugFontMgrJis1Nvn::~DebugFontMgrJis1Nvn() = default;

DebugFontMgrJis1Nvn::DebugFontMgrJis1Nvn() = default;

void DebugFontMgrJis1Nvn::initialize(Heap* heap, const char* shader_path, const char* font_path,
                                     const char* table_path, u32 unk)
{
    FileDevice::LoadArg load_arg = {};
    load_arg.heap = heap;

    load_arg.path = table_path;
    void* table_binary = FileDeviceMgr::instance()->tryLoad(load_arg);

    load_arg.path = font_path;
    load_arg.alignment = 0x1000;
    load_arg.buffer_size_alignment = 0x1000;
    void* font_binary = FileDeviceMgr::instance()->tryLoad(load_arg);
    u32 font_size = load_arg.read_size;

    load_arg.path = shader_path;
    void* shader_binary = FileDeviceMgr::instance()->tryLoad(load_arg);
    u32 shader_size = load_arg.read_size;

    initializeFromBinary(heap, shader_binary, shader_size, font_binary, font_size, table_binary,
                         unk);
}

// SMO
// NON_MATCHING: Stack
void DebugFontMgrJis1Nvn::initializeFromBinary(Heap* heap, void* shader_binary, u64 shader_size,
                                               void* font_binary, u64 font_size,
                                               const void* table_binary, u32 unk3)
{
    struct ShaderBinaryHeader
    {
        u32 offset1;
        u32 offset2;
        u32 shaderDataOffset;
        u32 offset4;
    };

    mFileData = table_binary;
    mBuffer1Size = unk3;

    NVNdevice* device = static_cast<GraphicsNvn*>(sead::Graphics::instance())->getNvnDevice();

    nvnProgramInitialize(&mNvnProgram, device);

    NVNmemoryPoolBuilder poolBuilder;
    nvnMemoryPoolBuilderSetDefaults(&poolBuilder);
    nvnMemoryPoolBuilderSetDevice(&poolBuilder, device);
    nvnMemoryPoolBuilderSetFlags(&poolBuilder, NVN_MEMORY_POOL_FLAGS_CPU_UNCACHED |
                                                   NVN_MEMORY_POOL_FLAGS_GPU_CACHED |
                                                   NVN_MEMORY_POOL_FLAGS_SHADER_CODE);

    size_t paddedShaderSize = (shader_size + 0xFFF) & ~0xFFF;

    nvnMemoryPoolBuilderSetStorage(&poolBuilder, shader_binary, paddedShaderSize);
    nvnMemoryPoolInitialize(&mPool2, &poolBuilder);

    NVNbufferBuilder bufferBuilder;
    nvnBufferBuilderSetDevice(&bufferBuilder, device);
    nvnBufferBuilderSetDefaults(&bufferBuilder);
    nvnBufferBuilderSetStorage(&bufferBuilder, &mPool2, 0, paddedShaderSize);
    nvnBufferInitialize(&mBuffer1, &bufferBuilder);

    NVNbufferAddress bufferAddress = nvnBufferGetAddress(&mBuffer1);

    ShaderBinaryHeader* header = reinterpret_cast<ShaderBinaryHeader*>(shader_binary);
    NVNshaderData data[2]{
        {bufferAddress + header->shaderDataOffset,
         reinterpret_cast<void*>(uintptr_t(shader_binary) + ptrdiff_t(header->offset1))},
        {bufferAddress + header->offset4,
         reinterpret_cast<void*>(uintptr_t(shader_binary) + ptrdiff_t(header->offset2))}};
    nvnProgramSetShaders(&mNvnProgram, sizeof(data) / sizeof(NVNshaderData), data);
    static size_t sPaddedBuffer1Size = (size_t(mBuffer1Size + 0x200) + 0xFFF) & ~0xFFF;

    nvnMemoryPoolBuilderSetDefaults(&poolBuilder);
    nvnMemoryPoolBuilderSetDevice(&poolBuilder, device);
    nvnMemoryPoolBuilderSetFlags(&poolBuilder, NVN_MEMORY_POOL_FLAGS_CPU_UNCACHED |
                                                   NVN_MEMORY_POOL_FLAGS_GPU_CACHED);
    void* storage = new (heap) char[sPaddedBuffer1Size];
    nvnMemoryPoolBuilderSetStorage(&poolBuilder, storage, sPaddedBuffer1Size);
    nvnMemoryPoolInitialize(&mPool3, &poolBuilder);

    nvnBufferBuilderSetDefaults(&bufferBuilder);
    nvnBufferBuilderSetDevice(&bufferBuilder, device);
    nvnBufferBuilderSetStorage(&bufferBuilder, &mPool3, 0, mBuffer1Size);
    nvnBufferInitialize(&mBuffer2, &bufferBuilder);
    mBuffer2Map = nvnBufferMap(&mBuffer2);

    NVNtextureBuilder texBuilder;
    nvnTextureBuilderSetDefaults(&texBuilder);
    nvnTextureBuilderSetDevice(&texBuilder, device);
    nvnTextureBuilderSetTarget(&texBuilder, NVN_TEXTURE_TARGET_2D);
    nvnTextureBuilderSetFormat(&texBuilder, NVN_FORMAT_RGTC1_UNORM);
    nvnTextureBuilderSetSize2D(&texBuilder, 1280, 1298);
    nvnTextureBuilderSetPackagedTextureData(
        &texBuilder, reinterpret_cast<void*>(uintptr_t(font_binary) + 0x200));

    nvnMemoryPoolBuilderSetDefaults(&poolBuilder);
    nvnMemoryPoolBuilderSetDevice(&poolBuilder, device);
    nvnMemoryPoolBuilderSetFlags(&poolBuilder, NVN_MEMORY_POOL_FLAGS_CPU_NO_ACCESS |
                                                   NVN_MEMORY_POOL_FLAGS_GPU_CACHED);
    nvnMemoryPoolBuilderSetStorage(&poolBuilder, font_binary, (font_size + 0xFFF) & ~0xFFF);
    nvnMemoryPoolInitialize(&mPool1, &poolBuilder);

    nvnTextureBuilderSetStorage(&texBuilder, &mPool1, 0x200);
    nvnTextureInitialize(&mNvnTexture, &texBuilder);

    CriticalSection* criticalSection2 =
        static_cast<GraphicsNvn*>(sead::Graphics::instance())->getCriticalSection2();
    criticalSection2->lock();
    int newTextureId = static_cast<GraphicsNvn*>(sead::Graphics::instance())->getNewTextureId();
    nvnTexturePoolRegisterTexture(
        static_cast<GraphicsNvn*>(sead::Graphics::instance())->getTexturePool(), newTextureId,
        &mNvnTexture, nullptr);
    criticalSection2->unlock();
    mNvnTextureHandle = nvnDeviceGetTextureHandle(
        device, newTextureId,
        static_cast<GraphicsNvn*>(sead::Graphics::instance())->getTextureSamplerID());
}

void DebugFontMgrJis1Nvn::swapUniformBlockBuffer()
{
    mUniformBlockBuffer.swap(mUniformBlockBuffer.getOffset(), mBuffer1Size);
    mUniformBlockFull = false;
}

float DebugFontMgrJis1Nvn::getHeight() const
{
    return 16.0f;
}
float DebugFontMgrJis1Nvn::getWidth() const
{
    return 16.0f;
}
float DebugFontMgrJis1Nvn::getCharWidth(char16_t c) const
{
    return c < 0x7F ? 8.0f : 16.0f;
}
u32 DebugFontMgrJis1Nvn::getMaxDrawNum() const
{
    return 0x80;
}

void DebugFontMgrJis1Nvn::begin(DrawContext* ctx) const
{
    if (mUniformBlockFull)
        return;
    nvnCommandBufferBindProgram(ctx->getCommandBuffer()->ToData()->pNvnCommandBuffer, &mNvnProgram,
                                31);
}
void DebugFontMgrJis1Nvn::end(DrawContext*) const {}

// missing print and searchCharIndexFormCharCode_

SEAD_SINGLETON_DISPOSER_IMPL(DebugFontMgrNvn)
DebugFontMgrNvn::~DebugFontMgrNvn() = default;

DebugFontMgrNvn::DebugFontMgrNvn() = default;

void DebugFontMgrNvn::initialize(Heap* heap, const char* shader_path, const char* font_path,
                                 u32 unk)
{
    FileDevice::LoadArg load_arg = {};

    load_arg.path = font_path;
    load_arg.heap = heap;
    load_arg.alignment = 0x1000;
    load_arg.buffer_size_alignment = 0x1000;
    void* font_binary = FileDeviceMgr::instance()->tryLoad(load_arg);
    u32 font_size = load_arg.read_size;

    load_arg.path = shader_path;
    void* shader_binary = FileDeviceMgr::instance()->tryLoad(load_arg);
    u32 shader_size = load_arg.read_size;

    initializeFromBinary(heap, shader_binary, shader_size, font_binary, font_size, unk);
}

// NON_MATCHING: stack frame and static-local slot layout differ; logic is identical
void DebugFontMgrNvn::initializeFromBinary(Heap* heap, void* shader_binary, u64 shader_size,
                                           void* font_binary, u64 font_size, u32 unk3)
{
    struct ShaderBinaryHeader
    {
        u32 offset1;
        u32 offset2;
        u32 shaderDataOffset;
        u32 offset4;
    };

    buffer1Size = unk3;

    NVNdevice* device = GraphicsNvn::instance()->getNvnDevice();

    nvnProgramInitialize(&nvnProgram, device);

    NVNmemoryPoolBuilder poolBuilder;
    nvnMemoryPoolBuilderSetDefaults(&poolBuilder);
    nvnMemoryPoolBuilderSetDevice(&poolBuilder, device);
    nvnMemoryPoolBuilderSetFlags(&poolBuilder, NVN_MEMORY_POOL_FLAGS_CPU_UNCACHED |
                                                   NVN_MEMORY_POOL_FLAGS_GPU_CACHED |
                                                   NVN_MEMORY_POOL_FLAGS_SHADER_CODE);

    size_t paddedShaderSize = (shader_size + 0xFFF) & ~size_t(0xFFF);

    nvnMemoryPoolBuilderSetStorage(&poolBuilder, shader_binary, paddedShaderSize);
    nvnMemoryPoolInitialize(&pool2, &poolBuilder);

    NVNbufferBuilder bufferBuilder;
    nvnBufferBuilderSetDevice(&bufferBuilder, device);
    nvnBufferBuilderSetDefaults(&bufferBuilder);
    nvnBufferBuilderSetStorage(&bufferBuilder, &pool2, 0, paddedShaderSize);
    nvnBufferInitialize(&buffer1, &bufferBuilder);

    NVNbufferAddress bufferAddress = nvnBufferGetAddress(&buffer1);

    ShaderBinaryHeader* header = reinterpret_cast<ShaderBinaryHeader*>(shader_binary);
    NVNshaderData data[2]{
        {bufferAddress + header->shaderDataOffset,
         reinterpret_cast<void*>(uintptr_t(shader_binary) + ptrdiff_t(header->offset1))},
        {bufferAddress + header->offset4,
         reinterpret_cast<void*>(uintptr_t(shader_binary) + ptrdiff_t(header->offset2))}};
    nvnProgramSetShaders(&nvnProgram, sizeof(data) / sizeof(NVNshaderData), data);

    static size_t sPaddedBuffer1Size = (size_t(buffer1Size + 0x200) + 0xFFF) & ~size_t(0xFFF);

    nvnMemoryPoolBuilderSetDefaults(&poolBuilder);
    nvnMemoryPoolBuilderSetDevice(&poolBuilder, device);
    nvnMemoryPoolBuilderSetFlags(&poolBuilder, NVN_MEMORY_POOL_FLAGS_CPU_UNCACHED |
                                                   NVN_MEMORY_POOL_FLAGS_GPU_CACHED);
    void* storage = new (heap, 0x1000) char[sPaddedBuffer1Size];
    nvnMemoryPoolBuilderSetStorage(&poolBuilder, storage, sPaddedBuffer1Size);
    nvnMemoryPoolInitialize(&pool3, &poolBuilder);

    nvnBufferBuilderSetDefaults(&bufferBuilder);
    nvnBufferBuilderSetDevice(&bufferBuilder, device);
    nvnBufferBuilderSetStorage(&bufferBuilder, &pool3, 0, buffer1Size);
    nvnBufferInitialize(&buffer2, &bufferBuilder);
    buffer2Map = nvnBufferMap(&buffer2);

    NVNtextureBuilder texBuilder;
    nvnTextureBuilderSetDefaults(&texBuilder);
    nvnTextureBuilderSetDevice(&texBuilder, device);
    nvnTextureBuilderSetTarget(&texBuilder, NVN_TEXTURE_TARGET_2D);
    nvnTextureBuilderSetFormat(&texBuilder, NVN_FORMAT_R8);
    nvnTextureBuilderSetSize2D(&texBuilder, 128, 128);
    nvnTextureBuilderSetPackagedTextureData(
        &texBuilder, reinterpret_cast<void*>(uintptr_t(font_binary) + 0x200));

    nvnMemoryPoolBuilderSetDefaults(&poolBuilder);
    nvnMemoryPoolBuilderSetDevice(&poolBuilder, device);
    nvnMemoryPoolBuilderSetFlags(&poolBuilder, NVN_MEMORY_POOL_FLAGS_CPU_NO_ACCESS |
                                                   NVN_MEMORY_POOL_FLAGS_GPU_CACHED);
    nvnMemoryPoolBuilderSetStorage(&poolBuilder, font_binary, (font_size + 0xFFF) & ~size_t(0xFFF));
    nvnMemoryPoolInitialize(&pool1, &poolBuilder);

    nvnTextureBuilderSetStorage(&texBuilder, &pool1, 0x200);
    nvnTextureInitialize(&nvnTexture, &texBuilder);

    CriticalSection* criticalSection2 = GraphicsNvn::instance()->getCriticalSection2();
    criticalSection2->lock();
    int newTextureId = GraphicsNvn::instance()->getNewTextureId();
    nvnTexturePoolRegisterTexture(GraphicsNvn::instance()->getTexturePool(), newTextureId,
                                  &nvnTexture, nullptr);
    criticalSection2->unlock();
    nvnTextureHandle = nvnDeviceGetTextureHandle(device, newTextureId,
                                                 GraphicsNvn::instance()->getTextureSamplerID());
}

void DebugFontMgrNvn::swapUniformBlockBuffer()
{
    mUniformBlockBuffer.swap(mUniformBlockBuffer.getOffset(), buffer1Size);
    mUniformBlockFull = false;
}

float DebugFontMgrNvn::getHeight() const
{
    return 16.0f;
}
float DebugFontMgrNvn::getWidth() const
{
    return 8.0f;
}
float DebugFontMgrNvn::getCharWidth(char16_t) const
{
    return 8.0f;
}
u32 DebugFontMgrNvn::getMaxDrawNum() const
{
    return 0x80;
}

void DebugFontMgrNvn::begin(DrawContext* ctx) const
{
    if (mUniformBlockFull)
        return;
    nvnCommandBufferBindProgram(ctx->getCommandBuffer()->ToData()->pNvnCommandBuffer, &nvnProgram,
                                NVN_SHADER_STAGE_ALL_GRAPHICS_BITS);
}
void DebugFontMgrNvn::end(DrawContext*) const {}

// NON_MATCHING: register allocation and instruction scheduling in the inlined matrix multiplies
// differ; the same operations are performed
void DebugFontMgrNvn::print(DrawContext* ctx, const Projection& proj, const Camera& cam,
                            const Matrix34f& mtx, const Color4f& color, const void* text,
                            int len) const
{
    if (mUniformBlockFull)
        return;

    NVNcommandBuffer* commandBuffer = ctx->getCommandBuffer()->ToData()->pNvnCommandBuffer;

    s32 numChars = len < 0x80 ? len : 0x80;
    u32 size = (u32(numChars) * 4 + 0x13f) & ~u32(0xff);
    u32 total = size + 0x100;

    u32 offset = mUniformBlockBuffer.fetchAddOffset(total);
    if (offset + total - mUniformBlockBuffer.getLastSwapOffset() > buffer1Size)
    {
        mUniformBlockFull = true;
        return;
    }

    if (len < 1)
        return;

    u32 bufferOffset = offset % buffer1Size;
    u8* base = static_cast<u8*>(buffer2Map) + bufferOffset;
    DebugFontVertexUniformBlock* vertexBlock = reinterpret_cast<DebugFontVertexUniformBlock*>(base);

    s32 count = 0;
    const char16_t* chars = static_cast<const char16_t*>(text);
    for (s32 i = 0; i < numChars; i++)
    {
        char16_t c = chars[i];
        if (c < 0x20)
            continue;
        vertexBlock->charIndices[count++] = c > 0x7e ? 0x1f : c - 0x20;
    }

    if (count == 0)
        return;

    Matrix44f mtxVP;
    mtxVP.setMul(proj.getDeviceProjectionMatrix(), cam.getMatrix());
    Matrix44f mtxMVP;
    mtxMVP.setMul(mtxVP, mtx);
    vertexBlock->mtxMVP = mtxMVP;

    NVNbufferAddress bufferAddress = nvnBufferGetAddress(&buffer2);
    nvnCommandBufferBindUniformBuffer(commandBuffer, NVN_SHADER_STAGE_VERTEX, 0,
                                      bufferAddress + bufferOffset, size);

    DebugFontFragmentUniformBlock* drawParam =
        reinterpret_cast<DebugFontFragmentUniformBlock*>(base + size);
    drawParam->color = color;
    drawParam->textureHandle = nvnTextureHandle;

    bufferAddress = nvnBufferGetAddress(&buffer2);
    nvnCommandBufferBindUniformBuffer(commandBuffer, NVN_SHADER_STAGE_FRAGMENT, 0,
                                      bufferAddress + bufferOffset + size,
                                      sizeof(DebugFontFragmentUniformBlock));

    nvnCommandBufferDrawArrays(commandBuffer, NVN_DRAW_PRIMITIVE_QUADS, 0, count * 4);
}

}  // namespace sead
