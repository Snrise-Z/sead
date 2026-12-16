#include "devenv/seadRegionLanguageMgr.h"

#include <container/seadSafeArray.h>
#include <filedevice/seadFileDeviceMgr.h>
#include <heap/seadHeap.h>
#include <prim/seadStringBuilder.h>

namespace sead
{
namespace
{
// clang-format off
// RegionLanguageID of every (language, region) combination, or -1 if the combination does not
// exist. Indexed with language * RegionID::size() + region.
const SafeArray<s8, LanguageID::size() * RegionID::size()> cRegionLanguageTable = {{
    // JP                     US                     EU                     KR                     CN                     TW
    RegionLanguageID::JPja, -1,                     -1,                     -1,                     -1,                     -1,                     // ja
    -1,                     RegionLanguageID::USen, RegionLanguageID::EUen, -1,                     -1,                     -1,                     // en
    -1,                     RegionLanguageID::USes, RegionLanguageID::EUes, -1,                     -1,                     -1,                     // es
    -1,                     RegionLanguageID::USfr, RegionLanguageID::EUfr, -1,                     -1,                     -1,                     // fr
    -1,                     -1,                     RegionLanguageID::EUde, -1,                     -1,                     -1,                     // de
    -1,                     -1,                     RegionLanguageID::EUit, -1,                     -1,                     -1,                     // it
    -1,                     RegionLanguageID::USpt, RegionLanguageID::EUpt, -1,                     -1,                     -1,                     // pt
    -1,                     -1,                     RegionLanguageID::EUnl, -1,                     -1,                     -1,                     // nl
    -1,                     -1,                     RegionLanguageID::EUru, -1,                     -1,                     -1,                     // ru
    -1,                     -1,                     -1,                     RegionLanguageID::KRko, -1,                     -1,                     // ko
    -1,                     -1,                     -1,                     -1,                     RegionLanguageID::CNzh, RegionLanguageID::TWzh  // zh
}};

// Region and language of every RegionLanguageID, stored as (region, language) pairs.
const SafeArray<u8, RegionLanguageID::size() * 2> cRegionTable = {{
    RegionID::JP, LanguageID::ja,  // JPja
    RegionID::US, LanguageID::en,  // USen
    RegionID::US, LanguageID::es,  // USes
    RegionID::US, LanguageID::fr,  // USfr
    RegionID::US, LanguageID::pt,  // USpt
    RegionID::EU, LanguageID::en,  // EUen
    RegionID::EU, LanguageID::es,  // EUes
    RegionID::EU, LanguageID::fr,  // EUfr
    RegionID::EU, LanguageID::de,  // EUde
    RegionID::EU, LanguageID::it,  // EUit
    RegionID::EU, LanguageID::pt,  // EUpt
    RegionID::EU, LanguageID::nl,  // EUnl
    RegionID::EU, LanguageID::ru,  // EUru
    RegionID::KR, LanguageID::ko,  // KRko
    RegionID::CN, LanguageID::zh,  // CNzh
    RegionID::TW, LanguageID::zh,  // TWzh
}};
// clang-format on
}  // namespace

RegionLanguageMgr::~RegionLanguageMgr()
{
    delete[] mRegionLanguageTextBuffer;
}

void RegionLanguageMgr::initialize(const InitArg& arg)
{
    if (mInitialized)
        return;

    FixedRingBuffer<RegionLanguageID, RegionLanguageID::size()> mask;
    if (!parseRegionLanguageMaskStr_(&mask, arg.mDefaultMaskStr))
    {
        for (auto it = RegionLanguageID::begin(); it != RegionLanguageID::end(); ++it)
            mask.pushBack(*it);
    }

    mRegionLanguageText = arg.mRegionLanguageText;

    if (arg.mRegionLanguageMaskFilePath != nullptr)
        loadMask_(&mask, arg);

    setRegionLanguageWithCheckMask_(getRegionFromSystem_(), getLanguageFromSystem_(), mask);
    mInitialized = true;
}

// NON_MATCHING: the original spills the RegionLanguageID/RegionID locals to the stack and reloads
// them around the comparisons; this build keeps them in registers. Control flow and results are
// identical.
void RegionLanguageMgr::setRegionLanguageWithCheckMask_(RegionID region, LanguageID language,
                                                        const RingBuffer<RegionLanguageID>& mask)
{
    RegionLanguageID regionLanguage;
    const s8 tableValue = cRegionLanguageTable[static_cast<s32>(language) * RegionID::size() +
                                               static_cast<s32>(region)];
    if (tableValue >= 0)
    {
        regionLanguage = RegionLanguageID(tableValue);
        for (const RegionLanguageID& id : mask)
        {
            if (id == regionLanguage)
            {
                mRegionLanguage = id;
                return;
            }
        }
    }

    for (const RegionLanguageID& id : mask)
    {
        RegionID maskRegion;
        maskRegion.setRelativeIndex(cRegionTable[static_cast<s32>(id) * 2]);
        if (maskRegion == region)
        {
            mRegionLanguage = id;
            return;
        }
    }

    mRegionLanguage = mask[0];
}

// NON_MATCHING: the original computes the token end iterator once before the loop, while this
// build evaluates tokenEnd() in the loop condition, and the temporary string constructed for the
// enum text comparison is not eliminated. The parsed result is identical.
bool RegionLanguageMgr::parseRegionLanguageMaskStr_(RingBuffer<RegionLanguageID>* mask,
                                                    const SafeStringBase<char>& str) const
{
    mask->clear();

    FixedSafeString<16> token;
    const SafeString delimiter(" ");

    SafeStringBase<char>::token_iterator it = str.tokenBegin(delimiter);
    while (it != str.tokenEnd(delimiter))
    {
        if (it.getAndForward(&token) != 4)
        {
            mask->clear();
            return false;
        }

        RegionLanguageID regionLanguage;
        if (!regionLanguage.fromText(token))
        {
            mask->clear();
            return false;
        }

        mask->pushBack(regionLanguage);
    }

    if (mask->empty())
    {
        mask->clear();
        return false;
    }

    return true;
}

SEAD_SINGLETON_DISPOSER_IMPL(RegionLanguageMgr)
}  // namespace sead
