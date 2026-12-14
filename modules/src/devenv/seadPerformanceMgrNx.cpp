#include <devenv/seadPerformanceMgrNx.h>

namespace sead
{
// The SDK does not name these performance configurations; the values come from the original
// .data (0x00020003 = Normal, 0x00010001 = Boost).
s32 PerformanceMgrNx::sPerformanceConfigurationNormal = 0x00020003;
s32 PerformanceMgrNx::sPerformanceConfigurationBoost = 0x00010001;

void PerformanceMgrNx::initialize()
{
    nn::oe::Initialize();
}

void PerformanceMgrNx::setPerformanceConfiguration(nn::oe::PerformanceMode mode, s32 config)
{
    if (mode == nn::oe::PerformanceMode_Boost)
        sPerformanceConfigurationBoost = config;
    else
        sPerformanceConfigurationNormal = config;

    nn::oe::SetPerformanceConfiguration(mode, config);
}

void PerformanceMgrNx::printPerformance() {}  // no-op in release builds

void PerformanceMgrNx::printPerformanceForConfiguration_(s32 config) {}  // no-op in release builds

void PerformanceMgrNx::setCPUPerformance1122MHz() {}  // no-op in release builds
}  // namespace sead
