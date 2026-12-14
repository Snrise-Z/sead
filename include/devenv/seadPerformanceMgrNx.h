#pragma once

#include <basis/seadTypes.h>
#include <nn/oe.h>

namespace sead
{
class PerformanceMgrNx
{
public:
    static void initialize();
    static void setPerformanceConfiguration(nn::oe::PerformanceMode mode, s32 config);
    static void printPerformance();
    static void printPerformanceForConfiguration_(s32 config);
    static void setCPUPerformance1122MHz();

private:
    static s32 sPerformanceConfigurationNormal;
    static s32 sPerformanceConfigurationBoost;
};
}  // namespace sead
