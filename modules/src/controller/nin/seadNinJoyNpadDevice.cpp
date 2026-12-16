#include <controller/nin/seadNinJoyNpadDevice.h>

namespace nn::hid
{
// Missing from the pinned NintendoSDK headers.
void SendVibrationValue(const VibrationDeviceHandle&, const VibrationValue&);
}  // namespace nn::hid

namespace sead
{
NinJoyNpadDevice::VibrationThread::~VibrationThread() = default;

// NON_MATCHING: identical semantics; on the empty-queue fallback path of RingBuffer::popFront clang
// emits stores that zero the copy of the popped request, and it turns the early-return unlock into
// a tail branch instead of sharing one epilogue with the other path.
void NinJoyNpadDevice::VibrationThread::calc_(s64)
{
    mCS.lock();

    if (mQueue.empty())
    {
        mCS.unlock();
        return;
    }

    const VibrationParam param = mQueue.popFront();
    mCS.unlock();
    nn::hid::SendVibrationValue(param.mHandle, param.mValue);
}
}  // namespace sead
