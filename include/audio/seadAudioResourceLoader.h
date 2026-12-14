#ifndef SEAD_AUDIO_RESOURCE_LOADER_H_
#define SEAD_AUDIO_RESOURCE_LOADER_H_

#include <basis/seadTypes.h>
#include <prim/seadRuntimeTypeInfo.h>

namespace sead
{
class AudioMgr;

// Base class of the sound resource loaders held by AudioMgr.
class AudioResourceLoader
{
    SEAD_RTTI_BASE(AudioResourceLoader)

public:
    virtual ~AudioResourceLoader() = default;

    virtual void initialize(AudioMgr& audioMgr) = 0;
    virtual void load() = 0;
    virtual void finalize() = 0;
};

static_assert(sizeof(AudioResourceLoader) == 0x8, "sead::AudioResourceLoader size mismatch");

}  // namespace sead

#endif  // SEAD_AUDIO_RESOURCE_LOADER_H_
