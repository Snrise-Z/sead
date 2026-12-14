#pragma once

#include "container/seadStrTreeMap.h"
#include "heap/seadDisposer.h"
#include "hostio/seadHostIONode.h"
#include "prim/seadSafeString.h"

namespace sead
{
class Heap;
class WriteStream;
class XmlDocument;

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

    // A scalar parameter and its default value.
    template <typename T>
    struct ParamValue
    {
        T value;
        T defaultValue;
    };

    // String parameters are heap allocated, so only pointers to them are stored.
    struct StringParamValue
    {
        SafeString* value;
        SafeString* defaultValue;
    };

    // Writes the current configuration to the given stream, as an XML document.
    void writeStream(WriteStream* stream);

protected:
    struct FileWriteCallback
    {
        virtual ~FileWriteCallback();
        virtual void save();
    };

    // Mirrors the value of one configuration parameter into the XML document.
    void updateXmlNodeJustAsTreeMapParamImpl_(SafeStringBase<char>& name, ParamValueType& param);

    u64 _28 = 0;                                     // 0x28
    XmlDocument* mDocument = nullptr;                // 0x30
    StrTreeMap<64, ParamValueType> mParams;          // 0x38
    StrTreeMap<64, SafeString> mParamNameJp;         // 0x58
    StrTreeMap<64, ParamValue<s32>> mIntParams;      // 0x78
    StrTreeMap<64, ParamValue<u32>> mUIntParams;     // 0x98
    StrTreeMap<64, ParamValue<f32>> mFloatParams;    // 0xb8
    StrTreeMap<64, StringParamValue> mStringParams;  // 0xd8
    StrTreeMap<64, ParamValue<bool>> mBoolParams;    // 0xf8
    u8 _118[0x30] = {};                              // 0x118
    Heap* mHeap = nullptr;                           // 0x148
    u8 _150[0x10] = {};                              // 0x150
};
}  // namespace sead
