#include <container/seadSafeArray.h>
#include <framework/seadMethodTree.h>
#include <prim/seadSafeString.h>

namespace sead
{
// This translation unit exists only to force the emission of SafeArray special members whose only
// instantiations live in game code that has not been decompiled yet. The original binary contains
// them because the game classes that own these arrays construct and destroy them.
void forceSafeArrayInstantiation()
{
    [[maybe_unused]] SafeArray<FixedSafeString<64>, 15> safeArray15;
    [[maybe_unused]] SafeArray<FixedSafeString<64>, 17> safeArray17;

    // NON_MATCHING: the stores of the inlined MethodTreeNode default constructor (mPauseFlag,
    // mPauseEventDelegate and mUserID) are scheduled differently from the original; the
    // construction and the resulting objects are identical.
    [[maybe_unused]] SafeArray<MethodTreeNode, 6> safeArrayMethodTreeNode;
}
}  // namespace sead
