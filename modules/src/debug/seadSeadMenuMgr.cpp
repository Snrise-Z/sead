#include <debug/seadSeadMenuMgr.h>

namespace sead
{
SeadMenuMgr* sSeadMenuMgr = nullptr;

void SeadMenuMgr::setVisibleButtonMaybe(s32 button0, s32 button1)
{
    mVisibleButton0 = button0;
    mVisibleButton1 = button1;
}
}  // namespace sead
