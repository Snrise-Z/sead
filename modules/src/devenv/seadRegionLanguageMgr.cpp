#include "devenv/seadRegionLanguageMgr.h"

namespace sead
{
RegionLanguageMgr::~RegionLanguageMgr()
{
    delete[] mRegionLanguageTextBuffer;
}

SEAD_SINGLETON_DISPOSER_IMPL(RegionLanguageMgr)
}  // namespace sead
