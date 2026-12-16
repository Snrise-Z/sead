#pragma once

#include <cstdarg>

#include <gfx/seadColor.h>
#include <math/seadBoundBox.h>
#include <math/seadMatrix.h>
#include <math/seadVector.h>

namespace sead
{
class Viewport;
class Camera;
class Projection;
class DrawContext;
class FontBase;
class DebugFontMgrNvn;

class TextWriter
{
public:
    explicit TextWriter(DrawContext* context);
    TextWriter(DrawContext* context, const Viewport* viewport);
    virtual ~TextWriter();

    static FontBase* getDefaultFont();
    static void setDefaultFont(FontBase* font);
    static void setupGraphics(DrawContext* context);
    void getCursorFromTopLeft(Vector2f* pos) const;
    void setCursorFromTopLeft(const Vector2f& pos);
    void setScaleFromFontSize(const Vector2f& fontSize);
    void setScaleFromFontHeight(float fontHeight);
    void setProjectionAndCamera(const Projection* projection, const Camera* camera);
    void setLineSpaceFromLineHeight(float lineHeight);
    void setFormatBuffer(char16_t*, int);
    void setDrawContext(DrawContext* context);
    const Viewport* getViewport() const { return mViewport; }
    void beginDraw();
    void endDraw();
    void printf(const char16_t* format, ...);
    void vprintfImpl_(const char16_t*, std::va_list, bool, BoundBox2f*);
    void printfWithCalcRect(BoundBox2f*, const char16_t*, ...);
    void printf(const char* format, ...);
    void vprintfImpl_(const char*, std::va_list, bool, BoundBox2f*);
    void printfWithCalcRect(BoundBox2f*, const char*, ...);
    void calcFormatStringRect(BoundBox2f*, const char16_t*, ...);
    void calcFormatStringRect(BoundBox2f*, const char*, ...);
    void printImpl_(const char16_t*, int, bool, BoundBox2f*, const Projection*, const Camera*);
    void printImpl_(const char16_t*, int, bool, BoundBox2f*);
    void printImpl_(const char*, int, bool, BoundBox2f*);

private:
    const Viewport* mViewport;      // 0x08
    const Projection* mProjection;  // 0x10
    const Camera* mCamera;          // 0x18
    FontBase* mFont;                // 0x20
    Vector2f mCursor;               // 0x28
    Vector2f mScale;                // 0x30
    Color4f mColor;                 // 0x38
    u32 _48;                        // 0x48
    f32 mLineSpace;                 // 0x4c
    const Matrix34f* mMatrix;       // 0x50
    f32 mMaxWidth;                  // 0x58
    char16_t* mFormatBuffer;        // 0x60
    s32 mFormatBufferSize;          // 0x68
    bool mEndedDrawing;             // 0x6c
    DrawContext* mDrawContext;      // 0x70

    static FontBase* sDefaultFont;

    friend class DebugMenuSkinDefault;
};
static_assert(sizeof(TextWriter) == 0x78);

}  // namespace sead
