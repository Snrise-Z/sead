#include <gfx/seadTextWriter.h>

#include <gfx/nvn/seadDebugFontMgrNvn.h>
#include <gfx/seadCamera.h>
#include <gfx/seadDrawContext.h>
#include <gfx/seadGraphicsContext.h>
#include <gfx/seadProjection.h>
#include <gfx/seadViewport.h>
#include <math/seadMathCalcCommon.h>
#include <prim/seadSafeString.h>
#include <prim/seadStringUtil.h>

namespace sead
{
FontBase* TextWriter::sDefaultFont = nullptr;

namespace
{
GraphicsContext sGraphicsContext;
}

TextWriter::TextWriter(DrawContext* context)
    : mViewport(nullptr), mProjection(nullptr), mCamera(nullptr), mFont(getDefaultFont()),
      mCursor(0.0f, 0.0f), mScale(1.0f, 1.0f), mColor(1.0f, 1.0f, 1.0f, 1.0f), _48(0),
      mLineSpace(0.0f), mMatrix(nullptr), mMaxWidth(MathCalcCommon<f32>::infinity()),
      mFormatBuffer(nullptr), mFormatBufferSize(0), mEndedDrawing(true), mDrawContext(context)
{
}

TextWriter::TextWriter(DrawContext* context, const Viewport* viewport)
    : mViewport(viewport), mProjection(nullptr), mCamera(nullptr), mFont(getDefaultFont()),
      mCursor(0.0f, 0.0f), mScale(1.0f, 1.0f), mColor(1.0f, 1.0f, 1.0f, 1.0f), _48(0),
      mLineSpace(0.0f), mMatrix(nullptr), mMaxWidth(MathCalcCommon<f32>::infinity()),
      mFormatBuffer(nullptr), mFormatBufferSize(0), mEndedDrawing(true), mDrawContext(context)
{
}

TextWriter::~TextWriter() {}

FontBase* TextWriter::getDefaultFont()
{
    if (sDefaultFont != nullptr)
        return sDefaultFont;

    return DebugFontMgrNvn::instance();
}

void TextWriter::setDefaultFont(FontBase* font)
{
    sDefaultFont = font;
}

void TextWriter::setupGraphics(DrawContext* context)
{
    sGraphicsContext.apply(context);
}

// NON_MATCHING: identical computation; only the register allocation for the vertical component
// differs
void TextWriter::setCursorFromTopLeft(const Vector2f& pos)
{
    mCursor.x = pos.x - mViewport->getSizeX() / 2.0f;
    mCursor.y = mViewport->getSizeY() / 2.0f - pos.y;
}

void TextWriter::beginDraw()
{
    mFont->begin(mDrawContext);
    mEndedDrawing = false;
}

void TextWriter::endDraw()
{
    mEndedDrawing = true;
    mFont->end(mDrawContext);
}

void TextWriter::printf(const char* format, ...)
{
    std::va_list args;
    va_start(args, format);
    vprintfImpl_(format, args, true, nullptr);
    va_end(args);
}

__attribute__((always_inline)) void TextWriter::vprintfImpl_(const char* format, std::va_list args,
                                                             bool draw, BoundBox2f* boundBox)
{
    char16_t buffer[512];

    char16_t* buf;
    s32 size;
    if (mFormatBuffer == nullptr)
    {
        buf = buffer;
        size = 512;
    }
    else
    {
        buf = mFormatBuffer;
        size = mFormatBufferSize;
    }

    char* staging = reinterpret_cast<char*>(buf) + size;
    BufferedSafeStringBase<char> str(staging, size);
    str.formatV(format, args);

    StringUtil::convertUtf8ToUtf16(buf, size, str.cstr(), size - 1);
    printImpl_(buf, -1, draw, boundBox);
}

// NON_MATCHING: identical logic; only register allocation and instruction scheduling in the
// text wrapping loop differ
void TextWriter::printImpl_(const char16_t* str, int len, bool draw, BoundBox2f* boundBox,
                            const Projection* projection, const Camera* camera)
{
    Matrix34f mtx;
    mtx.makeS(mScale.x, mScale.y, 1.0f);

    int maxDrawNum = mFont->getMaxDrawNum();
    f32 cursorX = mCursor.x;
    f32 cursorY = mCursor.y;
    f32 lineHeight = mFont->getHeight() * mScale.y;
    f32 maxWidth = mMaxWidth;

    if (boundBox != nullptr)
        boundBox->set(cursorX, cursorY - lineHeight, cursorX, cursorY);

    if (mEndedDrawing && draw)
        mFont->begin(mDrawContext);

    f32 lineX = cursorX;
    f32 wrapX = cursorX + maxWidth;
    int index = 0;

    for (;;)
    {
        char16_t c = str[index];
        int reason;
        int count;
        f32 advance = 0.0f;

        if (c == '\0')
        {
            reason = 0;
            count = 0;
        }
        else if (len < 0)
        {
            count = 0;
            for (;;)
            {
                if (c == '\n')
                {
                    reason = 1;
                    break;
                }
                if (count >= maxDrawNum)
                {
                    reason = 3;
                    break;
                }

                f32 charWidth = mFont->getCharWidth(c) * mScale.x;
                if (maxWidth != MathCalcCommon<f32>::infinity() &&
                    wrapX < lineX + advance + charWidth)
                {
                    reason = 2;
                    break;
                }

                advance += charWidth;
                count++;
                c = str[index + count];
                if (c == '\0')
                {
                    reason = 0;
                    break;
                }
            }
        }
        else
        {
            count = 0;
            for (;;)
            {
                if (index + count >= len)
                {
                    reason = 0;
                    break;
                }
                if (c == '\n')
                {
                    reason = 1;
                    break;
                }
                if (count >= maxDrawNum)
                {
                    reason = 3;
                    break;
                }

                f32 charWidth = mFont->getCharWidth(c) * mScale.x;
                if (maxWidth != MathCalcCommon<f32>::infinity() &&
                    wrapX < lineX + advance + charWidth)
                {
                    reason = 2;
                    break;
                }

                advance += charWidth;
                count++;
                c = str[index + count];
                if (c == '\0')
                {
                    reason = 0;
                    break;
                }
            }
        }

        if (count > 0 && draw)
        {
            mtx.setTranslation(lineX, cursorY - lineHeight, 0.0f);
            if (mMatrix != nullptr)
                mFont->print(mDrawContext, *projection, *camera, *mMatrix * mtx, mColor,
                             str + index, count);
            else
                mFont->print(mDrawContext, *projection, *camera, mtx, mColor, str + index, count);
        }

        if (boundBox != nullptr && count > 0)
        {
            f32 x = lineX + advance;
            f32 y = cursorY - lineHeight;
            boundBox->setMin(
                Vector2f(Mathf::min(boundBox->getMin().x, x), Mathf::min(boundBox->getMin().y, y)));
            boundBox->setMax(
                Vector2f(Mathf::max(boundBox->getMax().x, x), Mathf::max(boundBox->getMax().y, y)));
        }

        if (reason == 3)
        {
            lineX += advance;
            index += count;
        }
        else if (reason == 0)
        {
            if (draw)
            {
                if (mEndedDrawing)
                    mFont->end(mDrawContext);

                mCursor.x = lineX + advance;
                mCursor.y = cursorY;
            }
            return;
        }
        else
        {
            if (reason == 1)
                count++;

            index += count;
            cursorY -= lineHeight + mLineSpace;
            lineX = cursorX;
        }
    }
}

void TextWriter::printImpl_(const char16_t* str, int len, bool draw, BoundBox2f* boundBox)
{
    if (mProjection == nullptr || mCamera == nullptr)
    {
        if (draw)
        {
            OrthoProjection projection(1.0f, 2000.0f, *mViewport);
            OrthoCamera camera(projection);
            camera.updateViewMatrix();
            printImpl_(str, len, draw, boundBox, &projection, &camera);
            return;
        }
    }

    printImpl_(str, len, draw, boundBox, mProjection, mCamera);
}

void TextWriter::printImpl_(const char* str, int len, bool draw, BoundBox2f* boundBox)
{
    char16_t buffer[512];
    char16_t* buf = buffer;
    s32 size = 512;
    if (mFormatBuffer != nullptr)
    {
        buf = mFormatBuffer;
        size = mFormatBufferSize;
    }

    if (len >= 0)
        size = size < len + 1 ? size : len + 1;

    StringUtil::convertUtf8ToUtf16(buf, size, str, size - 1);
    printImpl_(buf, -1, draw, boundBox);
}

}  // namespace sead
