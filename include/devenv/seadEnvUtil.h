#pragma once

#include "prim/seadEnum.h"
#include "prim/seadSafeString.h"

namespace sead
{
SEAD_ENUM(RegionLanguageID, JPja, USen, USes, USfr, USpt, EUen, EUes, EUfr, EUde, EUit, EUpt, EUnl, EUru, KRko, CNzh, TWzh)
SEAD_ENUM(RegionID, JP, US, EU, KR, CN, TW)
SEAD_ENUM(LanguageID, ja, en, es, fr, de, it, pt, nl, ru, ko, zh)

/// Language/region information queried from the system (used until a RegionLanguageMgr exists).
RegionID getRegionFromSystem_();
LanguageID getLanguageFromSystem_();

/// Assigns `region` the index of the region whose name matches `name`.
/// Returns whether a matching region was found.
bool findRegionIndexByText(RegionID* region, const SafeString& name);

class EnvUtil
{
public:
    static bool getRegionLanguageFromString(RegionLanguageID* region, const SafeString& name);
    static const SafeString& getRomType();
    static RegionLanguageID getRegionLanguage();
    static RegionID getRegion();
    static s32 getEnvironmentVariable(BufferedSafeString* out, const SafeString& variable);
    static s32 resolveEnvronmentVariable(BufferedSafeString* out, const SafeString& str);
};
}  // namespace sead
