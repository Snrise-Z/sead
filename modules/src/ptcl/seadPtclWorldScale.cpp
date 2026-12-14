#include <ptcl/seadPtclWorldScale.h>

namespace sead
{
namespace ptcl
{

PtclWorldScale::PtclWorldScale()
{
    mScaleLimit = 100.0f;
    mRateLimit = 1.0f;
    mRotateLimit = 10.0f;
    mSpeedLimit = 10.0f;
    mCountLimit = 1000;
    update();
}

void PtclWorldScale::update()
{
    mScaleMinMaxLabel.format("Min=%5.1f,Max=%5.1f", -mScaleLimit, mScaleLimit);
    mScaleMinLabel.format("Min=0,Max=%5.1f", mScaleLimit);
    mRateMinMaxLabel.format("Min=%5.1f,Max=%5.1f", -mRateLimit, mRateLimit);
    mRateMinLabel.format("Min=0,Max=%5.1f", mRateLimit);
    mRateTenthMinLabel.format("Min=0,Max=%5.1f", mRateLimit / 10.0f);
    mRotateMinMaxMenuLabel.format("Min=%5.1f,Max=%5.1f,Menu=True,MenuDefault=Auto", -mRotateLimit,
                                  mRotateLimit);
    mRotateMinMenuLabel.format("Min=0,Max=%5.1f,Menu=True,MenuDefault=Auto", mRotateLimit);
    mSpeedMinMaxMenuLabel.format("Min=%5.1f,Max=%5.1f,Menu=True,MenuDefault=Auto", -mSpeedLimit,
                                 mSpeedLimit);
    mSpeedMinMenuLabel.format("Min=0,Max=%5.1f,Menu=True,MenuDefault=Auto", mSpeedLimit);
    mCountMinLabel.format("Min=0,Max=%d", mCountLimit);
    mCountMinOneLabel.format("Min=1,Max=%d", mCountLimit);

    mScaleMinMaxDisabledLabel.format("%s,IsEnable=False", mScaleMinMaxLabel.cstr());
    mScaleMinDisabledLabel.format("%s,IsEnable=False", mScaleMinLabel.cstr());
    mRateMinDisabledLabel.format("%s,IsEnable=False", mRateMinLabel.cstr());
    mRotateMinMaxMenuDisabledLabel.format("%s,IsEnable=False", mRotateMinMaxMenuLabel.cstr());
    mSpeedMinMaxMenuDisabledLabel.format("%s,IsEnable=False", mSpeedMinMaxMenuLabel.cstr());
    mSpeedMinMenuDisabledLabel.format("%s,IsEnable=False", mSpeedMinMenuLabel.cstr());
    mCountMinDisabledLabel.format("%s,IsEnable=False", mCountMinLabel.cstr());
    mRotateMinMenuDisabledLabel.format("%s,IsEnable=False", mRotateMinMenuLabel.cstr());
    mCountMinOneDisabledLabel.format("%s,IsEnable=False", mCountMinOneLabel.cstr());
    mRateMinMenuLabel.format("%s,Menu=True,MenuDefault=Auto", mRateMinLabel.cstr());

    mCountTenMinLabel.format("Min=0,Max=%d", mCountLimit * 10);
    mCountTenMinOneLabel.format("Min=1,Max=%d", mCountLimit * 10);
    mCountTenMinDisabledLabel.format("%s,IsEnable=False", mCountTenMinLabel.cstr());
    mCountTenMinOneDisabledLabel.format("%s,IsEnable=False", mCountTenMinOneLabel.cstr());
}

}  // namespace ptcl
}  // namespace sead
