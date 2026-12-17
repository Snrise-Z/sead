#include "controller/seadMaskControllerWrapper.h"

#include "prim/seadMemUtil.h"

namespace sead
{
const u32 MaskControllerWrapper::cPadConfigDefault[Controller::cPadIdx_Max] = {
    1u << Controller::cPadIdx_A,
    1u << Controller::cPadIdx_B,
    1u << Controller::cPadIdx_C,
    1u << Controller::cPadIdx_X,
    1u << Controller::cPadIdx_Y,
    1u << Controller::cPadIdx_Z,
    1u << Controller::cPadIdx_2,
    1u << Controller::cPadIdx_1,
    1u << Controller::cPadIdx_Home,
    1u << Controller::cPadIdx_Minus,
    1u << Controller::cPadIdx_Plus,
    1u << Controller::cPadIdx_Start,
    1u << Controller::cPadIdx_Select,
    1u << Controller::cPadIdx_L,
    1u << Controller::cPadIdx_R,
    1u << Controller::cPadIdx_Touch,
    1u << Controller::cPadIdx_Up,
    1u << Controller::cPadIdx_Down,
    1u << Controller::cPadIdx_Left,
    1u << Controller::cPadIdx_Right,
    1u << Controller::cPadIdx_LeftStickUp,
    1u << Controller::cPadIdx_LeftStickDown,
    1u << Controller::cPadIdx_LeftStickLeft,
    1u << Controller::cPadIdx_LeftStickRight,
    1u << Controller::cPadIdx_RightStickUp,
    1u << Controller::cPadIdx_RightStickDown,
    1u << Controller::cPadIdx_RightStickLeft,
    1u << Controller::cPadIdx_RightStickRight};

MaskControllerWrapper::MaskControllerWrapper()
{
    MemUtil::copy(mPadConfig, cPadConfigDefault, Controller::cPadIdx_Max * sizeof(u32));
}

void MaskControllerWrapper::calc(u32 prev_hold, bool prev_pointer_on)
{
    if (mIsEnable && mController && mController->isConnected())
    {
        mPadHold = BitFlag32(createPadMaskFromControllerPadMask_(mController->getHoldMask()));

        mLeftStick = mController->getLeftStick();
        mRightStick = mController->getRightStick();
        mLeftAnalogTrigger = mController->getLeftAnalogTrigger();
        mRightAnalogTrigger = mController->getRightAnalogTrigger();

        bool pointer_on = mController->isPointerOn();

        bool touchkey_hold = false;
        if (mTouchKeyBit >= 0)
            touchkey_hold = mPadHold.isOnBit(mTouchKeyBit);

        setPointerWithBound_(pointer_on, touchkey_hold, mController->getPointer());
        updateDerivativeParams_(createPadMaskFromControllerPadMask_(prev_hold), prev_pointer_on);
    }
    else
    {
        setIdle();
    }

    if (isIdle_())
        mIdleFrame++;
    else
        mIdleFrame = 0;
}

void MaskControllerWrapper::setPadConfig(s32 padbit_max, const u32* pad_config,
                                         bool enable_stickcross_emulation)
{
    if (padbit_max > 32)
        return;

    mPadBitMax = padbit_max;

    MemUtil::copy(mPadConfig, pad_config, padbit_max * sizeof(u32));

    mLeftStickCrossStartBit = -1;
    mRightStickCrossStartBit = -1;

    if (enable_stickcross_emulation)
    {
        for (s32 i = 0; i < padbit_max; i++)
        {
            if (pad_config[i] & (1u << Controller::cPadIdx_LeftStickUp))
                mLeftStickCrossStartBit = i;

            else if (pad_config[i] & (1u << Controller::cPadIdx_RightStickUp))
                mRightStickCrossStartBit = i;
        }
    }

    mTouchKeyBit = -1;

    for (s32 i = 0; i < padbit_max; i++)
    {
        if (pad_config[i] & (1u << Controller::cPadIdx_Touch))
        {
            mTouchKeyBit = i;
            break;
        }
    }
}

u32 MaskControllerWrapper::createPadMaskFromControllerPadMask_(u32 controller_mask) const
{
    u32 mask = 0;

    for (s32 i = 0; i < mPadBitMax; i++)
        mask |= (mPadConfig[i] & controller_mask) ? (1u << i) : 0;

    return mask;
}

}  // namespace sead
