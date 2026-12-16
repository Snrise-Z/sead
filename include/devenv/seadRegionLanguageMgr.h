#pragma once

#include <container/seadRingBuffer.h>
#include <devenv/seadEnvUtil.h>
#include <heap/seadDisposer.h>
#include <prim/seadSafeString.h>

namespace sead
{
class Heap;

class RegionLanguageMgr
{
    SEAD_SINGLETON_DISPOSER(RegionLanguageMgr)

public:
    struct InitArg
    {
        /// Mask string that is parsed if the mask file cannot be read.
        const char* mDefaultMaskStr = nullptr;  // 0x00
        /// Text used to represent the region language while the mask file is not loaded.
        SafeString mRegionLanguageText;  // 0x08
        /// Path of the file that provides the mask and the region language text.
        const char* mRegionLanguageMaskFilePath = nullptr;  // 0x18
        /// Path of the config file used in debug builds.
        const char* mDebugConfigFilePath = nullptr;  // 0x20
        Heap* mHeap = nullptr;                       // 0x28
    };

    void initialize(const InitArg& arg);

private:
    RegionLanguageMgr() = default;
    ~RegionLanguageMgr();

    void loadMask_(RingBuffer<RegionLanguageID>* mask, const InitArg& arg);
    bool parseRegionLanguageMaskStr_(RingBuffer<RegionLanguageID>* mask,
                                     const SafeStringBase<char>& str) const;
    void setRegionLanguageWithCheckMask_(RegionID region, LanguageID language,
                                         const RingBuffer<RegionLanguageID>& mask);

    RegionLanguageID mRegionLanguage;           // 0x20
    SafeStringBase<char> mRegionLanguageText;   // 0x28
    char* mRegionLanguageTextBuffer = nullptr;  // 0x38
    bool mInitialized = false;                  // 0x40
};
}  // namespace sead
