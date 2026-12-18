#include <math/seadMatrixCalcCommon.h>

namespace sead
{
template bool Matrix44CalcCommon<f32>::inverse(Base& o, const Base& n);
template bool Matrix44CalcCommon<double>::inverse(Base& o, const Base& n);
template bool Matrix44CalcCommon<f32>::isNan(const Base& n);
template void Matrix34CalcCommon<f32>::slerpTo(Base& o, const Base& from, const Base& to, f32 t);
template void Matrix33CalcCommon<f32>::slerpTo(Base& o, const Base& from, const Base& to, f32 t);
}  // namespace sead
