#include <gfx/seadGraphics.h>

#include <basis/seadNew.h>

namespace sead
{
Graphics* Graphics::sInstance = nullptr;

Graphics::DevicePosture Graphics::sDefaultDevicePosture = Graphics::cDevicePosture_Same;
f32 Graphics::sDefaultDeviceZScale = 1.0f;
f32 Graphics::sDefaultDeviceZOffset = 0.0f;

Graphics::Graphics() : mDrawLockCallback(nullptr), mDrawLockContext(nullptr) {}

Graphics::~Graphics() = default;

void Graphics::initialize(Heap* heap)
{
    mDrawLockContext = new (heap, 8) DrawLockContext();
    initializeDrawLockContext(heap);
    mDrawLockContext->lock();
    initializeImpl(heap);
    mDrawLockContext->unlock();
}

void Graphics::lockDrawContext()
{
    if (mDrawLockCallback)
        mDrawLockCallback(1);
    else
        mDrawLockContext->lock();
}

void Graphics::unlockDrawContext()
{
    if (mDrawLockCallback)
        mDrawLockCallback(0);
    else
        mDrawLockContext->unlock();
}

void Graphics::initializeDrawLockContext(Heap* heap)
{
    mDrawLockContext->initialize(heap);
}

}  // namespace sead
