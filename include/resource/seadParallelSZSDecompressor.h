#pragma once

#include <mc/seadCoreInfo.h>
#include <resource/seadDecompressor.h>
#include <resource/seadSZSDecompressor.h>
#include <thread/seadEvent.h>
#include <thread/seadThread.h>

namespace sead
{
class ParallelSZSDecompressor : public Decompressor
{
public:
    class DecompThread : public Thread
    {
    public:
        DecompThread(Heap* heap, s32 priority);
        ~DecompThread() override;

    protected:
        void calc_(MessageQueue::Element msg) override;

    private:
        friend class ParallelSZSDecompressor;

        SZSDecompressor::DecompContext mDecompContext;  // 0x100
        Event mSignalEvent;                             // 0x120
        Event mFinalEvent;                              // 0x150
        u8* mSrcBuffer;                                 // 0x180
        u32 mFileSize;                                  // 0x188
        u32 mWorkSize;                                  // 0x18c
        s32 mError;                                     // 0x190
    };

    ParallelSZSDecompressor(u32 workSize, s32 threadPriority, sead::Heap* heap, u8* workBuffer,
                            const CoreIdMask& mask);
    ~ParallelSZSDecompressor() override;

    u8* tryDecompFromDevice(const ResourceMgr::LoadArg& loadArg, Resource* resource, u32* outSize,
                            u32* outAllocSize, bool* outAllocated) override;

    void setDivSize(u32);

private:
    u32 mWorkSize;               // 0x78
    u8* mWorkBuffer;             // 0x80
    DecompThread mDecompThread;  // 0x88
};

static_assert(sizeof(ParallelSZSDecompressor::DecompThread) == 0x198);
static_assert(sizeof(ParallelSZSDecompressor) == 0x220);

}  // namespace sead
