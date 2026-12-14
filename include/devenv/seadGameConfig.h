#pragma once

#include "heap/seadDisposer.h"
#include "hostio/seadHostIONode.h"
#include "prim/seadSafeString.h"

namespace sead
{
class GameConfig : public hostio::Node
{
    SEAD_SINGLETON_DISPOSER(GameConfig)
    GameConfig();
    virtual ~GameConfig();

    static const SafeString cNodeName;

public:
    struct ParamValueType
    {
        enum Type
        {
            cType_Int = 0,
            cType_UInt = 1,
            cType_Float = 2,
            cType_String = 3,
            cType_Bool = 4,
            cType_Invalid = 5,
        };

        // The parameter value itself is stored in the per-type trees; this only holds the type.
        Type type;
    };

protected:
    struct FileWriteCallback
    {
        virtual ~FileWriteCallback();
        virtual void save();
    };
};
}  // namespace sead
