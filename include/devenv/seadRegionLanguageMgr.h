#pragma once

#include <container/seadRingBuffer.h>
#include <devenv/seadEnvUtil.h>
#include <heap/seadDisposer.h>
#include <prim/seadSafeString.h>

namespace sead
{
class Heap;
class LanguageID;

class RegionLanguageMgr
{
    SEAD_SINGLETON_DISPOSER(RegionLanguageMgr)

public:
    struct InitArg;

    void initialize(const InitArg& arg);

private:
    RegionLanguageMgr() = default;
    ~RegionLanguageMgr();

    void loadMask_(RingBuffer<RegionLanguageID>* mask, const InitArg& arg);
    void parseRegionLanguageMaskStr_(RingBuffer<RegionLanguageID>* mask,
                                     const SafeStringBase<char>& str) const;
    void setRegionLanguageWithCheckMask_(RegionID region, LanguageID language,
                                         const RingBuffer<RegionLanguageID>& mask);

    RegionLanguageID mRegionLanguage;           // 0x20
    SafeStringBase<char> mRegionLanguageText;   // 0x28
    char* mRegionLanguageTextBuffer = nullptr;  // 0x38
    bool mInitialized = false;                  // 0x40
};
}  // namespace sead
