#pragma once

#include "basis/seadTypes.h"
#include "gfx/seadColor.h"
#include "math/seadVector.h"
#include "prim/seadSafeString.h"

namespace sead
{
namespace hostio
{
/// Host I/O context. A Context collects the properties that a Reflexible object exposes, so that a
/// host application (e.g. a debugger) can inspect and modify them.
///
/// Host I/O is compiled out of release builds: the property setters below are then empty inline
/// functions, which lets callers pass their arguments without the calls showing up in the code.
class Context
{
public:
    void addBool(const SafeString& name, const bool* value, const SafeString& meta);
    void addS32(const SafeString& name, const s32* value, const SafeString& meta);
    void addU32(const SafeString& name, const u32* value, const SafeString& meta);
    void addF32(const SafeString& name, const f32* value, const SafeString& meta);
    void addString(const SafeString& name, const SafeString* value, const SafeString& meta);
    void addVec2f(const SafeString& name, const Vector2f* value, const SafeString& meta);
    void addVec3f(const SafeString& name, const Vector3f* value, const SafeString& meta);
    void addVec4f(const SafeString& name, const Vector4f* value, const SafeString& meta);
    void addColor4f(const SafeString& name, const Color4f* value, const SafeString& meta);
};

#ifndef SEAD_DEBUG
inline void Context::addBool(const SafeString&, const bool*, const SafeString&) {}
inline void Context::addS32(const SafeString&, const s32*, const SafeString&) {}
inline void Context::addU32(const SafeString&, const u32*, const SafeString&) {}
inline void Context::addF32(const SafeString&, const f32*, const SafeString&) {}
inline void Context::addString(const SafeString&, const SafeString*, const SafeString&) {}
inline void Context::addVec2f(const SafeString&, const Vector2f*, const SafeString&) {}
inline void Context::addVec3f(const SafeString&, const Vector3f*, const SafeString&) {}
inline void Context::addVec4f(const SafeString&, const Vector4f*, const SafeString&) {}
inline void Context::addColor4f(const SafeString&, const Color4f*, const SafeString&) {}
#endif
}  // namespace hostio
}  // namespace sead
