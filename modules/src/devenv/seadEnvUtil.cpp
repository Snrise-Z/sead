#include "devenv/seadEnvUtil.h"

#include <prim/seadSafeString.hpp>

namespace sead
{
// NON_MATCHING: SafeStringBase::isEqual issues an extra termination-assurance call that the
// original inlines away; the resulting region language is identical.
bool EnvUtil::getRegionLanguageFromString(RegionLanguageID* region, const SafeString& name)
{
    const s32 count = RegionLanguageID::size();
    for (s32 i = 0; i < count; ++i)
    {
        if (name.isEqual(RegionLanguageID::text(i)))
        {
            region->setRelativeIndex(i);
            return true;
        }
    }
    return false;
}

// NON_MATCHING: SafeStringBase::isEqual issues an extra termination-assurance call that the
// original inlines away; the search result is identical.
bool findRegionIndexByText(RegionID* region, const SafeString& name)
{
    const s32 count = RegionID::size();
    // The original expands all six region comparisons; reproduce that here.
#pragma clang loop unroll(full)
    for (s32 i = 0; i < count; ++i)
    {
        if (name.isEqual(RegionID::text(i)))
        {
            region->setRelativeIndex(i);
            return true;
        }
    }
    return false;
}
}  // namespace sead
