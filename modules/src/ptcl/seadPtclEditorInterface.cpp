#include <ptcl/seadPtclEditorInterface.h>

namespace sead
{
namespace ptcl
{

PtclEditorInterface::PtclEditorInterface()
{
    mMatrix = Matrix34f::ident;
    mMatrix2 = Matrix34f::ident;
    mFactor = 1.0f;
    mManager = nullptr;

    for (s32 i = 0; i < 16; i++)
        mIndexLabels[i].format("[%d]", i);
    mNumber1Label = "数値１";
    mNumber2Label = "数値２";

    mColor = Color4f(1.0f, 1.0f, 1.0f, 1.0f);
}

}  // namespace ptcl
}  // namespace sead
