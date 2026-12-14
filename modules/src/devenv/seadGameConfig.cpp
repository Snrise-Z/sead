#include "devenv/seadGameConfig.h"

#include "Game/seadXmlDocument.h"
#include "Game/seadXmlElement.h"
#include "Game/seadXmlUtil.h"
#include "container/seadStrTreeMap.h"
#include "container/seadTreeMap.h"
#include "filedevice/seadFileDevice.h"
#include "filedevice/seadFileDeviceMgr.h"
#include "prim/seadDelegate.h"

namespace sead
{
SEAD_SINGLETON_DISPOSER_IMPL(GameConfig)

const SafeString GameConfig::cNodeName = "sead::GameConfig";

GameConfig::GameConfig() {}

GameConfig::~GameConfig() {}

void GameConfig::writeStream(WriteStream* stream)
{
    Delegate2<GameConfig, SafeStringBase<char>&, ParamValueType&> delegate(
        this, &GameConfig::updateXmlNodeJustAsTreeMapParamImpl_);
    mParams.forEach(delegate);

    mDocument->save(stream, mHeap, false, nullptr);
}

// NON_MATCHING: the pointer to the Japanese name is materialised with a conditional select instead
// of a branch, and the "nameJp" attribute name is built after the lookup rather than before it;
// only the instruction selection and scheduling differ, the behaviour is identical.
void GameConfig::updateXmlNodeJustAsTreeMapParamImpl_(SafeStringBase<char>& name,
                                                      ParamValueType& param)
{
    bool isDefault;
    SafeString value;

    switch (param.type)
    {
    case ParamValueType::cType_Int:
    {
        auto* node = mIntParams.find(name);
        isDefault = node->value().value == node->value().defaultValue;

        FormatFixedSafeString<128> str("%d", node->value().value);
        value = str;
        break;
    }
    case ParamValueType::cType_UInt:
    {
        auto* node = mUIntParams.find(name);
        isDefault = node->value().value == node->value().defaultValue;

        FormatFixedSafeString<128> str("%u", node->value().value);
        value = str;
        break;
    }
    case ParamValueType::cType_Float:
    {
        auto* node = mFloatParams.find(name);
        isDefault = node->value().value == node->value().defaultValue;

        FormatFixedSafeString<128> str("%f", node->value().value);
        value = str;
        break;
    }
    case ParamValueType::cType_String:
    {
        auto* node = mStringParams.find(name);
        isDefault = *node->value().value == *node->value().defaultValue;
        value = *node->value().value;
        break;
    }
    case ParamValueType::cType_Bool:
    {
        auto* node = mBoolParams.find(name);
        isDefault = node->value().value == node->value().defaultValue;
        value = node->value().value ? "true" : "false";
        break;
    }
    case ParamValueType::cType_Invalid:
        return;
    default:
        isDefault = false;
        break;
    }

    XmlElement* root = mDocument->getRootElement();
    XmlElement* element = root->findElementByAbsolutePath_(name);
    if (element)
    {
        if (isDefault)
            element->detachAll();
        else
            element->updateAttribute("value", value, mHeap);
    }
    else if (!isDefault)
    {
        element = XmlUtil::createBackChildAndSetupElement(root, name, "", mHeap);
        element->expandAttributeList(2, mHeap);
        element->addAttribute("value", value, mHeap);

        auto* nameNode = mParamNameJp.find(name);
        const SafeString* nameJp = nullptr;
        if (nameNode)
            nameJp = &nameNode->value();

        element->addAttribute("nameJp", *nameJp, mHeap);
    }
}

void GameConfig::FileWriteCallback::save()
{
    // FIXME
    // Do not remove FileHandle. While this may appear to be useless, it has the effect of forcing
    // FileHandle's vtable to be placed in this translation unit, which inhibits undesirable
    // inlining.
    FileHandle handle;
    FileDeviceMgr::instance()->tryOpen(&handle, "dummy", FileDevice::cFileOpenFlag_WriteOnly, 0);
}

// The parameter map traversal is normally instantiated by GameConfig::writeStream.
using ConfigParamContext = StrTreeMap<64, GameConfig::ParamValueType>::ForEachConstContext<
    Delegate2<GameConfig, SafeStringBase<char>&, GameConfig::ParamValueType&>>;
using ConfigParamDelegate = Delegate1<ConfigParamContext, TreeMapNode<SafeStringBase<char>>*>;
// GameConfig::writeStream stores &ForEachConstContext::call in its delegate, so instantiating the
// traversal alone is not enough to emit the callback.
template void ConfigParamContext::call(TreeMapNode<SafeStringBase<char>>* node);
template void TreeMapImpl<SafeStringBase<char>>::forEach<ConfigParamDelegate>(
    TreeMapNode<SafeStringBase<char>>* node, const ConfigParamDelegate& fun);
}  // namespace sead
