#include <math/seadMatrixCalcCommon.h>

namespace sead
{
template bool Matrix44CalcCommon<f32>::inverse(Base& o, const Base& n);
template bool Matrix44CalcCommon<double>::inverse(Base& o, const Base& n);
template bool Matrix44CalcCommon<f32>::isNan(const Base& n);
}  // namespace sead
