#pragma once

#include <basis/seadTypes.h>
#include <gfx/seadCamera.h>
#include <gfx/seadColor.h>
#include <gfx/seadPrimitiveRenderer.h>
#include <gfx/seadProjection.h>
#include <gfx/seadTextWriter.h>
#include <math/seadVector.h>
#include <prim/seadRuntimeTypeInfo.h>
#include <prim/seadSafeString.h>

namespace sead
{
class DrawContext;
class Viewport;

/// Base class for debug menu skins. A skin draws the menu's primitives and text through a
/// DrawInstance, which bundles the drawing state that is common to every skin.
class DebugMenuSkinBase
{
    SEAD_RTTI_BASE(DebugMenuSkinBase)

public:
    /// Per-frame drawing state handed to the skin's draw functions.
    class DrawInstance
    {
    public:
        explicit DrawInstance(DrawContext* context)
            : mPrimitiveDrawer(context), mTextWriter(context), mDrawContext(context)
        {
        }

        OrthoProjection mProjection;       // 0x00
        OrthoCamera mCamera;               // 0xb0
        PrimitiveDrawer mPrimitiveDrawer;  // 0x110
        TextWriter mTextWriter;            // 0x138
        DrawContext* mDrawContext;         // 0x1b0
    };

    virtual ~DebugMenuSkinBase();

    virtual void beginDrawImage(DrawInstance* instance, const Viewport* viewport) = 0;
    virtual void endDrawImage(DrawInstance* instance) = 0;
    virtual void drawBackground(DrawInstance* instance, const Vector3f& pos,
                                const Vector2f& size) = 0;
    virtual void drawTitleBackground(DrawInstance* instance, const Vector3f& pos,
                                     const Vector2f& size) = 0;
    virtual void drawItemBackground(DrawInstance* instance, const Vector3f& pos,
                                    const Vector2f& size) = 0;
    virtual void drawScrollBar(DrawInstance* instance, const Vector3f& pos, const Vector2f& size,
                               f32 offset, f32 length) = 0;
    virtual void drawQuad(DrawInstance* instance, const Vector3f& pos, const Vector2f& size,
                          const Color4f& color0, const Color4f& color1, bool transparent) = 0;
    virtual void beginDrawText(DrawInstance* instance, const Viewport* viewport) = 0;
    virtual void endDrawText(DrawInstance* instance) = 0;
    virtual void drawTitleText(DrawInstance* instance, const Vector3f& pos,
                               const SafeStringBase<char>& text) = 0;
    virtual void drawItemText(DrawInstance* instance, const Vector3f& pos,
                              const SafeStringBase<char>& text) = 0;
    virtual void drawCursorText(DrawInstance* instance, const Vector3f& pos) = 0;
    /// Draws the "[-]"/"[+]" prefix of a folder item and returns its length.
    virtual s32 drawFolderText(DrawInstance* instance, const Vector3f& pos, bool folder) = 0;
    virtual void drawText(DrawInstance* instance, const Vector3f& pos,
                          const SafeStringBase<char>& text, const Color4f& color) = 0;
    virtual f32 getLineHeight() = 0;
    virtual f32 getFontWidth() = 0;
};

static_assert(sizeof(DebugMenuSkinBase::DrawInstance) == 0x1b8,
              "sead::DebugMenuSkinBase::DrawInstance size mismatch");

}  // namespace sead
