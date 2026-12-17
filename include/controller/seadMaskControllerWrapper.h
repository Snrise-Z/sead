#pragma once

#include "controller/seadControllerWrapperBase.h"

namespace sead
{
/// Controller wrapper that remaps the controller's pad bits to its own pad bits,
/// leaving every unmapped pad bit off.
class MaskControllerWrapper : public ControllerWrapperBase
{
    SEAD_RTTI_OVERRIDE(MaskControllerWrapper, ControllerWrapperBase)

public:
    /// Pad bit mask that forwards every pad bit at the same position.
    static const u32 cPadConfigDefault[Controller::cPadIdx_Max];

    MaskControllerWrapper();
    ~MaskControllerWrapper() override = default;

    void calc(u32 prev_hold, bool prev_pointer_on) override;
    void setPadConfig(s32 padbit_max, const u32* pad_config, bool enable_stickcross_emulation);

protected:
    u32 createPadMaskFromControllerPadMask_(u32 controller_mask) const;

    // Controller pad bit mask that is forwarded to each pad bit of this wrapper.
    u32 mPadConfig[cPadIdx_MaxBase];
};
}  // namespace sead
