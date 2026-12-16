#include <debug/seadDebugMenuSkinDefault.h>

#include <devenv/seadFontMgr.h>
#include <gfx/seadDrawContext.h>
#include <gfx/seadViewport.h>

namespace sead
{

// Defined here, next to DebugMenuSkinDefault, so that the derived class's destructor can be
// inlined away exactly as it is in the original.
DebugMenuSkinBase::~DebugMenuSkinBase() = default;

Color4f DebugMenuSkinDefault::sBackgroundColor0(0.1328125f, 0.54296875f, 0.1328125f, 1.0f);
Color4f DebugMenuSkinDefault::sBackgroundColor1(0.0f, 0.5f, 0.0f, 1.0f);
Color4f DebugMenuSkinDefault::sTitleColor0(0.0f, 0.39f, 0.0f, 1.0f);
Color4f DebugMenuSkinDefault::sTitleColor1(0.0f, 0.3f, 0.0f, 1.0f);
Color4f DebugMenuSkinDefault::sItemColor(0.0328125f, 0.44296875f, 0.0328125f, 1.0f);
Color4f DebugMenuSkinDefault::sScrollBarColor(1.0f, 1.0f, 1.0f, 0.4f);
SafeStringBase<char> DebugMenuSkinDefault::sCursorText(">");

DebugMenuSkinDefault::DebugMenuSkinDefault() : mLineHeight(0.0f), mFontWidth(0.0f)
{
    FontBase* font = TextWriter::getDefaultFont();
    if (!font)
        return;

    mLineHeight = font->getHeight();
    mFontWidth = font->getCharWidth('m');
}

void DebugMenuSkinDefault::beginDrawImage(DrawInstance* instance, const Viewport* viewport)
{
    instance->mProjection.setByViewport(*viewport);
    instance->mCamera.setByOrthoProjection(instance->mProjection);
    instance->mCamera.updateViewMatrix();
    instance->mPrimitiveDrawer.setCamera(&instance->mCamera);
    instance->mPrimitiveDrawer.setProjection(&instance->mProjection);
    TextWriter::setupGraphics(instance->mDrawContext);
    instance->mPrimitiveDrawer.begin();
}

void DebugMenuSkinDefault::endDrawImage(DrawInstance* instance)
{
    instance->mPrimitiveDrawer.end();
}

void DebugMenuSkinDefault::drawBackground(DrawInstance* instance, const Vector3f& pos,
                                          const Vector2f& size)
{
    drawQuad(instance, pos, size, sBackgroundColor0, sBackgroundColor1, false);
}

void DebugMenuSkinDefault::drawTitleBackground(DrawInstance* instance, const Vector3f& pos,
                                               const Vector2f& size)
{
    drawQuad(instance, pos, size, sTitleColor0, sTitleColor1, false);
}

void DebugMenuSkinDefault::drawItemBackground(DrawInstance* instance, const Vector3f& pos,
                                              const Vector2f& size)
{
    drawQuad(instance, pos, size, sBackgroundColor0, sItemColor, false);
}

// NON_MATCHING: the original loads the drawQuad virtual function pointer before computing the
// scroll bar geometry, while our build schedules that load after the stores; only instruction
// scheduling differs.
void DebugMenuSkinDefault::drawScrollBar(DrawInstance* instance, const Vector3f& pos,
                                         const Vector2f& size, f32 offset, f32 length)
{
    drawQuad(instance, pos, size, sScrollBarColor, sScrollBarColor, false);

    const Vector3f bar_pos(pos.x, pos.y - size.y * offset, 0.0f);
    const Vector2f bar_size(size.x, (length - offset) * size.y);
    drawQuad(instance, bar_pos, bar_size, Color4f::cWhite, Color4f::cWhite, false);
}

void DebugMenuSkinDefault::drawQuad(DrawInstance* instance, const Vector3f& pos,
                                    const Vector2f& size, const Color4f& color0,
                                    const Color4f& color1, bool transparent)
{
    PrimitiveDrawer::QuadArg arg;
    arg.mCenter.set(size.x * 0.5f + pos.x, pos.y - size.y * 0.5f, pos.z);
    arg.mSize = size;

    if (transparent)
        arg.setColorHorizontal(color0, color1);
    else
        arg.setColor(color0, color1);

    instance->mPrimitiveDrawer.drawQuad(arg);
}

void DebugMenuSkinDefault::beginDrawText(DrawInstance* instance, const Viewport* viewport)
{
    instance->mTextWriter.mViewport = viewport;
    TextWriter::setupGraphics(instance->mDrawContext);
    instance->mTextWriter.beginDraw();
}

void DebugMenuSkinDefault::endDrawText(DrawInstance* instance)
{
    instance->mTextWriter.endDraw();
}

void DebugMenuSkinDefault::drawTitleText(DrawInstance* instance, const Vector3f& pos,
                                         const SafeStringBase<char>& text)
{
    drawText(instance, pos, text, Color4f::cWhite);
}

void DebugMenuSkinDefault::drawItemText(DrawInstance* instance, const Vector3f& pos,
                                        const SafeStringBase<char>& text)
{
    drawText(instance, pos, text, Color4f::cWhite);
}

void DebugMenuSkinDefault::drawCursorText(DrawInstance* instance, const Vector3f& pos)
{
    drawText(instance, pos, sCursorText, Color4f::cWhite);
}

s32 DebugMenuSkinDefault::drawFolderText(DrawInstance* instance, const Vector3f& pos, bool folder)
{
    const SafeStringBase<char> text(folder ? "[+]" : "[-]");
    drawText(instance, pos, text, Color4f::cWhite);
    return text.calcLength();
}

void DebugMenuSkinDefault::drawText(DrawInstance* instance, const Vector3f& pos,
                                    const SafeStringBase<char>& text, const Color4f& color)
{
    instance->mTextWriter.mCursor.x = pos.x;
    instance->mTextWriter.mCursor.y = pos.y;
    instance->mTextWriter.mColor = color;
    instance->mTextWriter.printImpl_(text.cstr(), -1, true, nullptr);
}

f32 DebugMenuSkinDefault::getLineHeight()
{
    return mLineHeight;
}

f32 DebugMenuSkinDefault::getFontWidth()
{
    return mFontWidth;
}

}  // namespace sead
