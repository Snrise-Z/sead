#include <resource/seadParallelSZSDecompressor.h>

#include <filedevice/seadFileDeviceMgr.h>
#include <heap/seadHeapMgr.h>
#include <math/seadMathCalcCommon.h>
#include <prim/seadRuntimeTypeInfo.h>
#include <resource/seadResource.h>

namespace sead
{
ParallelSZSDecompressor::DecompThread::DecompThread(Heap* heap, s32 priority)
    : Thread("DecompThread", heap, priority, MessageQueue::BlockType::Blocking, 0x7fffffff, 0x1000,
             0x20),
      mDecompContext(), mSignalEvent(), mFinalEvent(), mSrcBuffer(nullptr), mFileSize(0),
      mWorkSize(0), mError(0)
{
    mFinalEvent.initialize(false);
    mSignalEvent.initialize(false);
    mSignalEvent.setSignal();
}

ParallelSZSDecompressor::DecompThread::~DecompThread() = default;

// NON_MATCHING: the operands of a commutative pointer addition are emitted in the opposite order
// and the message index is kept in a slightly different form; the logic is identical.
void ParallelSZSDecompressor::DecompThread::calc_(MessageQueue::Element msg)
{
    if (mError < 0)
        return;

    const u32 index = msg - 1;
    u8* src = (index & 1) != 0 ? mSrcBuffer + mWorkSize : mSrcBuffer;
    const u32 size = Mathu::min(mWorkSize, mFileSize - mWorkSize * index);

    s32 error = SZSDecompressor::streamDecomp(&mDecompContext, src, size);
    if (error == 0)
    {
        mSignalEvent.setSignal();
    }
    else if (error < 0)
    {
        mError = error;
        mSignalEvent.setSignal();
    }

    mFinalEvent.setSignal();
}

ParallelSZSDecompressor::ParallelSZSDecompressor(u32 workSize, s32 threadPriority, Heap* heap,
                                                 u8* workBuffer, const CoreIdMask& mask)
    : Decompressor("szs"), mWorkBuffer(workBuffer), mDecompThread(heap, threadPriority)
{
    mWorkSize = Mathu::roundUpPow2(workSize, FileDevice::cBufferMinAlignment);
    mDecompThread.setAffinity(mask);
    mDecompThread.start();
}

ParallelSZSDecompressor::~ParallelSZSDecompressor()
{
    Thread* thread = &mDecompThread;
    thread->quitAndWaitDoneSingleThread(false);
}

// NON_MATCHING: register allocation differs (the destination-buffer flag is kept on the stack
// instead of in a register) and the compiler uses equivalent instruction selections for the
// alignment rounding and the DirectResource alignment computation; the logic is identical.
u8* ParallelSZSDecompressor::tryDecompFromDevice(const ResourceMgr::LoadArg& loadArg,
                                                 Resource* resource, u32* outSize,
                                                 u32* outAllocSize, bool* outAllocated)
{
    Heap* heap = loadArg.load_data_heap;
    if (heap == NULL)
        heap = HeapMgr::sInstancePtr->getCurrentHeap();

    if ((loadArg.load_data_buffer_alignment & (FileDevice::cBufferMinAlignment - 1)) != 0)
        return NULL;

    FileHandle handle;
    FileDevice* device;
    u8* src;

    if (loadArg.device != NULL)
        device = loadArg.device->tryOpen(&handle, loadArg.path, FileDevice::cFileOpenFlag_ReadOnly,
                                         loadArg.div_size);
    else
        device = FileDeviceMgr::instance()->tryOpen(
            &handle, loadArg.path, FileDevice::cFileOpenFlag_ReadOnly, loadArg.div_size);

    if (device != NULL)
    {
        u32 fileSize = handle.getFileSize();

        if ((src = mWorkBuffer, src != NULL) ||
            (src = new (heap, -FileDevice::cBufferMinAlignment) u8[mWorkSize * 2], src != NULL))
        {
            u32 bytesRead = 0;
            if (handle.tryRead(&bytesRead, src, Mathu::min(mWorkSize, fileSize)))
            {
                if (bytesRead >= 0x10)
                {
                    u32 decompSize = SZSDecompressor::getDecompSize(src);
                    s32 decompAlignment = SZSDecompressor::getDecompAlignment(src);

                    u32 allocSize = loadArg.load_data_buffer_size;
                    u8* dst = loadArg.load_data_buffer;

                    if (decompSize > allocSize && allocSize != 0)
                        decompSize = allocSize;

                    bool allocated = false;
                    if (loadArg.load_data_buffer_alignment != 0)
                        allocSize = Mathu::roundUp(decompSize, loadArg.load_data_buffer_alignment);
                    else
                        allocSize = Mathu::roundUpPow2(decompSize, 0x20);

                    if (dst == NULL)
                    {
                        DirectResource* directResource =
                            DynamicCast<DirectResource, Resource>(resource);
                        if (directResource != NULL)
                        {
                            s32 alignment = loadArg.load_data_alignment;
                            if (alignment != 0)
                                decompAlignment = (alignment < 0x20) ? 0x20 : alignment;

                            else
                            {
                                if (decompAlignment == 0)
                                    decompAlignment = directResource->getLoadDataAlignment();

                                decompAlignment =
                                    ((loadArg.instance_alignment < 0) ? -1 : 1) *
                                    ((decompAlignment < 0x20) ? 0x20 : decompAlignment);
                            }
                        }

                        else
                            decompAlignment = -(((loadArg.instance_alignment < 0) ? -1 : 1) << 5);

                        dst = new (heap, decompAlignment) u8[allocSize];

                        if (dst != NULL)
                            allocated = true;
                    }

                    if (dst != NULL)
                    {
                        s32 error;
                        if (bytesRead < mWorkSize)
                            error = SZSDecompressor::decomp(dst, allocSize, src, mWorkSize);

                        else
                        {
                            Thread* thread = &mDecompThread;
                            mDecompThread.mSignalEvent.wait();
                            mDecompThread.mSignalEvent.resetSignal();

                            mDecompThread.mDecompContext.initialize(dst);
                            mDecompThread.mDecompContext.forceDestCount = decompSize;
                            mDecompThread.mSrcBuffer = src;
                            mDecompThread.mFileSize = fileSize;
                            mDecompThread.mWorkSize = mWorkSize;
                            mDecompThread.mError = 0;

                            error = 0;
                            u32 msg = 1;
                            if (bytesRead < fileSize)
                            {
                                do
                                {
                                    mDecompThread.mFinalEvent.resetSignal();
                                    thread->sendMessage(msg, MessageQueue::BlockType::Blocking);

                                    u32 readSize = 0;
                                    u8* buffer = (msg & 1) != 0 ? src + mWorkSize : src;
                                    if (!handle.tryRead(
                                            &readSize, buffer,
                                            Mathu::min(mWorkSize, fileSize - bytesRead)))
                                    {
                                        error = -1;
                                        break;
                                    }

                                    bytesRead += readSize;
                                    mDecompThread.mFinalEvent.wait();
                                    msg++;

                                    if (bytesRead >= fileSize)
                                        break;

                                    error = mDecompThread.mError;
                                } while (error >= 0);
                            }

                            if (error >= 0)
                            {
                                mDecompThread.mFinalEvent.resetSignal();
                                thread->sendMessage(msg, MessageQueue::BlockType::Blocking);
                                mDecompThread.mFinalEvent.wait();
                            }
                        }

                        if (!(error < 0))
                        {
                            if (mWorkBuffer == NULL)
                                delete[] src;

                            if (outSize != NULL)
                                *outSize = decompSize;

                            if (outAllocSize != NULL)
                                *outAllocSize = allocSize;

                            if (outAllocated != NULL)
                                *outAllocated = allocated;

                            return dst;
                        }

                        if (allocated)
                            delete[] dst;
                    }
                }
            }

            if (mWorkBuffer == NULL)
                delete[] src;
        }
    }

    return NULL;
}

}  // namespace sead
