/* Hi-res HUD text (wc1-re issue 29): in flight, the enhanced renderer shows
 * the HUD's text at twice the resolution. Text in the 6-row cockpit font is
 * shown in Trov's double-resolution redraw of it
 * (third_party/double-resolution-cockpit-font) while the game's cockpit font
 * is the original English one; HUD messages, and cockpit text under a
 * translation, in FONTS.FNT's conversation font.
 *
 * The game still draws all its text at 320x200. DrawFontGlyph records each
 * letter as it draws it: the cell, the character, its colour and the cell's
 * pixels before and after. Letters drawn off screen follow the copy that puts
 * them on the screen. At each present, the letters the frame still shows are
 * drawn again on a 640x400 layer, with the mouse cursor above them, and
 * gl_renderer.c draws the layer over the frame: over their cells' background
 * colour, or for transparent text over a frame without the game's letters. */
#include "game.h"

#include "video_internal.h"

#include <stdlib.h>
#include <string.h>

/* Generated from third_party/double-resolution-cockpit-font (CC BY 4.0). */
extern const unsigned char g_abHiResCockpitFont[];
extern const unsigned int g_nHiResCockpitFontSize;

#define HIRES_HUD_GLYPH_CAPACITY 1024
/* Text drawn off screen, such as the nav map's labels, until it is copied. */
#define HIRES_HUD_OFFSCREEN_GLYPH_CAPACITY 512
#define HIRES_HUD_CELL_WIDTH 16
#define HIRES_HUD_CELL_HEIGHT 8
#define HIRES_HUD_TEXT_FONT 0
/* FONTS.FNT's cockpit font, as the Kilrathi Saga and DOS releases ship it:
 * its size and SDL_crc32. The Spanish and Polish catalogs add their letters
 * to it, so only English text matches. */
#define HIRES_HUD_COCKPIT_FONT 2
#define HIRES_HUD_COCKPIT_FONT_SIZE 4324
#define HIRES_HUD_COCKPIT_FONT_CRC 0x9126bdacu

typedef struct HiResGlyph {
    const unsigned char *buffer;
    unsigned short stride;
    short x;
    short y;
    unsigned char width;
    unsigned char height;
    unsigned char character;
    unsigned char colour;
    unsigned char background;
    unsigned char centered;
    unsigned char before[HIRES_HUD_CELL_WIDTH * HIRES_HUD_CELL_HEIGHT];
    unsigned char after[HIRES_HUD_CELL_WIDTH * HIRES_HUD_CELL_HEIGHT];
} HiResGlyph;

/* Recorded glyphs, in the order they were stored. A glyph being removed is
 * marked with a width of 0 until SweepHiResGlyphs. */
typedef struct HiResGlyphList {
    HiResGlyph *glyphs;
    unsigned int count;
    unsigned int capacity;
} HiResGlyphList;

/* The layer gl_renderer.c draws: an index and a coverage byte per pixel. */
static unsigned char g_abHiResLayer[SDL_HIRES_WIDTH * SDL_HIRES_HEIGHT * 2];
static int g_bHiResLayerVisible;
static int g_bHiResLayerDirty;
/* The frame without the mouse cursor, which letters are checked against. */
static unsigned char g_abHiResCheckFrame[SDL_FRAME_WIDTH * SDL_FRAME_HEIGHT];
static int g_bHiResHudFonts;
static unsigned char *g_pHiResFont;
static size_t g_nHiResFontSize;
static int g_bHiResFontUnavailable;
/* 1 when the game's cockpit font is the original, -1 when it is not, 0
 * until checked. */
static int g_nHiResCockpitFontOriginal;
static HiResGlyph g_aHiResGlyphs[HIRES_HUD_GLYPH_CAPACITY];
static HiResGlyph g_aHiResOffscreenGlyphs[HIRES_HUD_OFFSCREEN_GLYPH_CAPACITY];
/* The letters on the screen, and those drawn off screen. */
static HiResGlyphList g_stHiResGlyphs = {g_aHiResGlyphs, 0,
                                         HIRES_HUD_GLYPH_CAPACITY};
static HiResGlyphList g_stHiResOffscreenGlyphs = {
    g_aHiResOffscreenGlyphs, 0, HIRES_HUD_OFFSCREEN_GLYPH_CAPACITY};
static HiResGlyph g_stPendingHiResGlyph;
static int g_bHiResGlyphPending;

/* Keep a private copy, so its lifetime does not depend on scene fonts; a
 * font that cannot be read is not tried again. */
static int LoadHiResFont(void)
{
    if (g_pHiResFont == 0 && !g_bHiResFontUnavailable) {
        g_pHiResFont = SdlLoadFontCopy(HIRES_HUD_TEXT_FONT, &g_nHiResFontSize);
        g_bHiResFontUnavailable = g_pHiResFont == 0;
    }
    return g_pHiResFont != 0;
}

/* Whether the game's cockpit font, as it loads with the selected catalog, is
 * the original that the double-resolution font redraws: with any other, its
 * characters may not be the redrawn ones. */
static int HiResCockpitFontIsOriginal(void)
{
    unsigned char *font;
    size_t size;

    if (g_nHiResCockpitFontOriginal == 0) {
        font = SdlLoadFontCopy(HIRES_HUD_COCKPIT_FONT, &size);
        g_nHiResCockpitFontOriginal =
            font != 0 && size == HIRES_HUD_COCKPIT_FONT_SIZE &&
                    SDL_crc32(0, font, size) == HIRES_HUD_COCKPIT_FONT_CRC
                ? 1
                : -1;
        free(font);
    }
    return g_nHiResCockpitFontOriginal > 0;
}

/* The hi-res font for text the game draws in cells this many rows tall, or
 * NULL: the double-resolution cockpit font for the cockpit font's 6-row
 * cells, when it applies, and otherwise the conversation font. */
static const unsigned char *HiResFontFor(int cellHeight, size_t *size)
{
    if (cellHeight == 6 && HiResCockpitFontIsOriginal()) {
        *size = g_nHiResCockpitFontSize;
        return g_abHiResCockpitFont;
    }
    *size = 0;
    if (!LoadHiResFont())
        return 0;
    *size = g_nHiResFontSize;
    return g_pHiResFont;
}

/* Forgets every recorded glyph. */
static void ForgetHiResGlyphs(void)
{
    g_stHiResGlyphs.count = 0;
    g_stHiResOffscreenGlyphs.count = 0;
    g_bHiResGlyphPending = 0;
}

/* A catalog change must discard both the cached font and recorded glyphs.
 * Keep the user's option, so the next draw loads the newly selected font. */
void SdlResetHiResHudFont(void)
{
    free(g_pHiResFont);
    g_pHiResFont = 0;
    g_nHiResFontSize = 0;
    g_bHiResFontUnavailable = 0;
    g_nHiResCockpitFontOriginal = 0;
    ForgetHiResGlyphs();
    g_bHiResLayerVisible = 0;
}

/* A hi-res font's bitmap of a character, or NULL when it has none. */
static const unsigned char *FindHiResGlyph(const unsigned char *data,
                                           size_t size,
                                           unsigned char character,
                                           int *width, int *height)
{
    size_t offset;
    size_t pixel;

    if (data == 0)
        return 0;
    *width = data[4 + character];
    *height = data[0] | (data[1] << 8);
    offset = (size_t)data[0x104 + character] |
             ((size_t)data[0x204 + character] << 8);
    if (*width == 0 || *height <= 0 || offset < 772 ||
        offset + (size_t)*width * (size_t)*height > size)
        return 0;
    /* Original unused code-page slots can have a width and a valid offset
     * but no ink. Preserve the game's glyph instead of covering it with a
     * blank replacement. Spaces intentionally have no ink. */
    if (character == ' ' || character == 0xa0)
        return data + offset;
    for (pixel = 0; pixel < (size_t)*width * (size_t)*height; pixel++) {
        if (data[offset + pixel] != 0xff && data[offset + pixel] != data[3])
            return data + offset;
    }
    return 0;
}

void SdlSetHiResHudFonts(int enabled)
{
    g_bHiResHudFonts = enabled != 0;
    if (!g_bHiResHudFonts)
        ForgetHiResGlyphs();
}

static int SdlHiResHudFontsActive(void)
{
    return g_bHiResHudFonts && SdlGlOverlayReady() &&
        g_1_bSpaceFlightActive != 0;
}

/* The list that records the glyphs drawn into a buffer. */
static HiResGlyphList *HiResGlyphsIn(const unsigned char *buffer)
{
    return buffer == g_101_stScrViewInfo.pixels ? &g_stHiResGlyphs
                                                : &g_stHiResOffscreenGlyphs;
}

/* Removes the glyphs marked with a width of 0, keeping the others' order. */
static void SweepHiResGlyphs(HiResGlyphList *list)
{
    unsigned int index;
    unsigned int kept;

    kept = 0;
    for (index = 0; index < list->count; index++) {
        if (list->glyphs[index].width == 0)
            continue;
        if (kept != index)
            list->glyphs[kept] = list->glyphs[index];
        kept++;
    }
    list->count = kept;
}

/* DrawFontGlyph, before it draws a HUD-font character: keeps what the cell
 * showed. Text drawn off screen keeps its buffer's coordinates until
 * SdlCopyHiResGlyphs. */
int SdlBeginHiResGlyph(const Viewport *view, int cursorX, int y, int width,
                       int height, unsigned char character,
                       unsigned char colour, unsigned char background,
                       int centered)
{
    HiResGlyph *glyph;
    const HiResGlyph *previous;
    const HiResGlyphList *list;
    const unsigned char *screen;
    const unsigned char *font;
    size_t fontSize;
    unsigned int index;
    long offset;
    long stride;
    int hiResWidth;
    int hiResHeight;
    int pixel;
    int row;

    g_bHiResGlyphPending = 0;
    screen = g_101_stScrViewInfo.pixels;
    if (!SdlHiResHudFontsActive() || view == 0 || view->pixels == 0 ||
        view->rowOffsets == 0 || screen == 0 || width <= 0 ||
        height < 2 || width > HIRES_HUD_CELL_WIDTH ||
        height > HIRES_HUD_CELL_HEIGHT || y < 0)
        return 0;
    if (height != 6) {
        /* print_message_text copies the default 8-pixel context and clips it
         * to this cockpit-specific message area. Other users of that font,
         * including nav descriptions and modal menus, keep their own text. */
        if (height != 8 || !centered || background != 0xff ||
            view->pixels != screen || view->left != g_stHudMessageOrigin.x ||
            view->right != 319 - g_stHudMessageOrigin.x ||
            view->top != g_stHudMessageOrigin.y + g_49_nViewportOffsetY ||
            view->bottom != view->top + 60)
            return 0;
        /* ClearHudMessageDisplay repaints the subtitle in the space clear
         * colour before restoring its saved background. Those erase glyphs
         * can match an empty black frame indefinitely; they are not text. */
        if (colour == g_cPrimaryViewBufferColour) {
            for (index = 0; index < g_stHiResGlyphs.count; index++) {
                if (g_stHiResGlyphs.glyphs[index].height == 8)
                    g_stHiResGlyphs.glyphs[index].width = 0;
            }
            SweepHiResGlyphs(&g_stHiResGlyphs);
            return 0;
        }
    }
    font = HiResFontFor(height, &fontSize);
    if (FindHiResGlyph(font, fontSize, character, &hiResWidth,
                       &hiResHeight) == 0)
        return 0;
    if (view->top == y && (view->rowOffsets[y] & 0x8000) != 0)
        offset = cursorX;
    else
        offset = (long)view->rowOffsets[y] + cursorX;
    stride = (long)view->rowOffsets[y + 1] - view->rowOffsets[y];
    if (view->pixels == screen && stride != SDL_FRAME_WIDTH)
        return 0;
    if (offset < 0 || stride < width || stride > 0xffff ||
        offset % stride + width > stride ||
        (view->pixels == screen &&
         offset / stride + height > SDL_FRAME_HEIGHT))
        return 0;
    for (row = 1; row < height; row++) {
        if ((long)view->rowOffsets[y + row] + cursorX !=
            offset + (long)row * stride)
            return 0;
    }
    glyph = &g_stPendingHiResGlyph;
    glyph->buffer = view->pixels;
    glyph->stride = (unsigned short)stride;
    glyph->x = (short)(offset % stride);
    glyph->y = (short)(offset / stride);
    glyph->width = (unsigned char)width;
    glyph->height = (unsigned char)height;
    glyph->character = character;
    glyph->colour = colour;
    glyph->background = background;
    glyph->centered = centered != 0;
    for (row = 0; row < height; row++)
        memcpy(glyph->before + row * width,
               view->pixels + offset + (long)row * stride, (size_t)width);
    /* Transparent text is redrawn every flight frame over pixels the cockpit
     * copy may have kept: reuse the clean background recorded under them,
     * pixel by pixel. */
    if (background == 0xff) {
        list = HiResGlyphsIn(view->pixels);
        for (index = 0; index < list->count; index++) {
            previous = &list->glyphs[index];
            if (previous->buffer != glyph->buffer ||
                previous->stride != glyph->stride ||
                previous->x != glyph->x || previous->y != glyph->y ||
                previous->width != width || previous->height != height ||
                previous->character != character ||
                previous->background != 0xff)
                continue;
            for (pixel = 0; pixel < width * height; pixel++) {
                if (previous->after[pixel] != previous->before[pixel] &&
                    glyph->before[pixel] == previous->after[pixel])
                    glyph->before[pixel] = previous->before[pixel];
            }
            break;
        }
    }
    g_bHiResGlyphPending = 1;
    return 1;
}

/* Keeps a glyph in a list, replacing one recorded at the same place and
 * forgetting those its cell covers, such as a space of earlier text, which no
 * ink keeps shown. A full list starts over: text still shown is recorded
 * again when next drawn, and until then it simply shows in the game's own
 * font. */
static void StoreHiResGlyph(HiResGlyphList *list, const HiResGlyph *glyph)
{
    const HiResGlyph *other;
    unsigned int index;
    int covered = 0;

    for (index = 0; index < list->count; index++) {
        other = &list->glyphs[index];
        if (other->buffer != glyph->buffer ||
            (other->x == glyph->x && other->y == glyph->y))
            continue;
        if (other->x < glyph->x + glyph->width &&
            glyph->x < other->x + other->width &&
            other->y < glyph->y + glyph->height &&
            glyph->y < other->y + other->height) {
            list->glyphs[index].width = 0;
            covered = 1;
        }
    }
    if (covered)
        SweepHiResGlyphs(list);
    for (index = 0; index < list->count; index++) {
        if (list->glyphs[index].buffer == glyph->buffer &&
            list->glyphs[index].x == glyph->x &&
            list->glyphs[index].y == glyph->y)
            break;
    }
    if (index == list->count) {
        if (list->count == list->capacity)
            list->count = index = 0;
        list->count++;
    }
    list->glyphs[index] = *glyph;
}

static int HiResGlyphMatches(const HiResGlyph *glyph,
                             const unsigned char *pixels, long stride,
                             int x, int y)
{
    int row;

    for (row = 0; row < glyph->height; row++) {
        if (memcmp(glyph->after + row * glyph->width,
                   pixels + (long)(y + row) * stride + x, glyph->width) != 0)
            return 0;
    }
    return 1;
}

/* After the game drew the glyph: keep the cell's new pixels and replace any
 * earlier glyph recorded at the same place. */
void SdlEndHiResGlyph(void)
{
    HiResGlyph *glyph;
    const unsigned char *cell;
    int row;

    if (!g_bHiResGlyphPending)
        return;
    g_bHiResGlyphPending = 0;
    glyph = &g_stPendingHiResGlyph;
    cell = glyph->buffer + (long)glyph->y * glyph->stride + glyph->x;
    for (row = 0; row < glyph->height; row++)
        memcpy(glyph->after + row * glyph->width,
               cell + (long)row * glyph->stride, glyph->width);
    StoreHiResGlyph(HiResGlyphsIn(glyph->buffer), glyph);
}

/* After CopyViewportContents copied an off-screen buffer to the screen: the
 * glyphs it still shows there follow it; the others are forgotten. */
void SdlCopyHiResGlyphs(const Viewport *source, const Viewport *destination)
{
    const unsigned char *screen;
    HiResGlyph copied;
    HiResGlyph *glyph;
    long stride;
    unsigned int index;
    int inside;
    int x;
    int y;

    screen = g_101_stScrViewInfo.pixels;
    if (!SdlHiResHudFontsActive() || source == 0 || destination == 0 ||
        screen == 0 || destination->pixels != screen ||
        source->pixels == screen || source->rowOffsets == 0 ||
        source->top < 0 || source->top >= source->bottom ||
        g_stHiResOffscreenGlyphs.count == 0)
        return;
    stride = (long)source->rowOffsets[source->top + 1] -
             source->rowOffsets[source->top];
    for (index = 0; index < g_stHiResOffscreenGlyphs.count; index++) {
        glyph = &g_stHiResOffscreenGlyphs.glyphs[index];
        inside = glyph->buffer == source->pixels && glyph->stride == stride &&
            glyph->x >= source->left && glyph->y >= source->top &&
            glyph->x + glyph->width - 1 <= source->right &&
            glyph->y + glyph->height - 1 <= source->bottom;
        if (!inside)
            continue;
        if (!HiResGlyphMatches(glyph, source->pixels, stride, glyph->x,
                               glyph->y)) {
            glyph->width = 0;
            continue;
        }
        x = glyph->x - source->left + destination->left;
        y = glyph->y - source->top + destination->top;
        if (x < 0 || y < 0 || x + glyph->width > SDL_FRAME_WIDTH ||
            y + glyph->height > SDL_FRAME_HEIGHT)
            continue;
        copied = *glyph;
        copied.buffer = screen;
        copied.stride = SDL_FRAME_WIDTH;
        copied.x = (short)x;
        copied.y = (short)y;
        StoreHiResGlyph(&g_stHiResGlyphs, &copied);
    }
    SweepHiResGlyphs(&g_stHiResOffscreenGlyphs);
}

/* A pixel of a glyph's cell in a 320x200 frame. */
static unsigned char HiResCellPixel(const HiResGlyph *glyph,
                                    const unsigned char *frame, int pixel)
{
    return frame[(glyph->y + pixel / glyph->width) * SDL_FRAME_WIDTH +
                 glyph->x + pixel % glyph->width];
}

/* Whether the glyph's letter drew this pixel of its cell. */
static int HiResGlyphInk(const HiResGlyph *glyph, int pixel)
{
    if (glyph->background == 0xff)
        return glyph->after[pixel] != glyph->before[pixel];
    return glyph->after[pixel] != glyph->background;
}

/* Whether the frame still shows a glyph: a letter stays while all its ink
 * does. On a background of one colour, as on the VDUs, the game may draw over
 * the rest of its cell, as the weapon display's ship does over its gun's
 * name; DrawHiResCovers draws that above the hi-res letter. Transparent
 * text, such as a comm message, stays while the stars behind it move: a space
 * dropped with them would split its line in two (#84). */
static int HiResGlyphStillShown(const HiResGlyph *glyph,
                                const unsigned char *frame)
{
    int inked = 0;
    int pixel;

    for (pixel = 0; pixel < glyph->width * glyph->height; pixel++) {
        if (!HiResGlyphInk(glyph, pixel))
            continue;
        inked = 1;
        if (HiResCellPixel(glyph, frame, pixel) != glyph->after[pixel])
            return 0;
    }
    /* A space has no ink to go by. On a background of one colour it stays
     * while its cell does, and does not paint that colour over a view
     * without its text (#82); a transparent one paints nothing. */
    if (!inked && glyph->background != 0xff)
        return HiResGlyphMatches(glyph, frame, SDL_FRAME_WIDTH, glyph->x,
                                 glyph->y);
    return 1;
}

/* The hi-res font keeps its letter spacing in each glyph's leading columns. */
static int HiResLeadingBlank(const unsigned char *bitmap, int width,
                             int height, unsigned char background)
{
    int column;
    int row;
    unsigned char value;

    for (column = 0; column < width; column++) {
        for (row = 0; row < height; row++) {
            value = bitmap[row * width + column];
            if (value != 0xff && value != background)
                return column;
        }
    }
    return width;
}

/* Rows top to bottom, then left to right, so a line's glyphs are adjacent. */
static int CompareHiResGlyphs(const void *left, const void *right)
{
    const HiResGlyph *first = (const HiResGlyph *)left;
    const HiResGlyph *second = (const HiResGlyph *)right;

    if (first->y != second->y)
        return first->y - second->y;
    return first->x - second->x;
}

static void SetHiResPixel(int x, int y, unsigned char index)
{
    unsigned char *pixel;

    if (x < 0 || y < 0 || x >= SDL_HIRES_WIDTH || y >= SDL_HIRES_HEIGHT)
        return;
    pixel = g_abHiResLayer + ((size_t)y * SDL_HIRES_WIDTH + x) * 2;
    pixel[0] = index;
    pixel[1] = 0xff;
}

/* Sets the layer's pixels under the frame's pixel (x, y). */
static void SetHiResBlock(int x, int y, unsigned char index)
{
    int column;
    int row;

    for (row = 0; row < SDL_HIRES_SCALE; row++) {
        for (column = 0; column < SDL_HIRES_SCALE; column++)
            SetHiResPixel(x * SDL_HIRES_SCALE + column,
                          y * SDL_HIRES_SCALE + row, index);
    }
}

/* Copy the drawn cursor above the text at twice its size, masked by the
 * cursor's restore spans. */
static void CompositeHiResMouseCursor(const unsigned char *pixels)
{
    unsigned char coverage[sizeof(g_abInputCursorBehind)];
    Viewport viewport;
    int x;
    int y;

    if (g_6_bCurrentInputCursorBackgroundCapturedState == 0 ||
        g_nMouseCursorDrawDepth <= 0 ||
        g_16_stEventQueuePointerData.viewport == 0 ||
        g_16_stEventQueuePointerData.shape == 0 ||
        g_101_stScrViewInfo.pixels != pixels)
        return;
    /* Glyph validation has finished with this scratch frame. */
    memset(g_abHiResCheckFrame, 0, sizeof(g_abHiResCheckFrame));
    memset(coverage, 0xff, sizeof(coverage));
    viewport = g_101_stScrViewInfo;
    viewport.pixels = g_abHiResCheckFrame;
    viewport.allocation = g_abHiResCheckFrame;
    RestoreSpriteBackground(&viewport, coverage,
                            (short)g_4_nCapturedInputCursorX,
                            (short)g_10_nSavedPointerY,
                            g_16_stEventQueuePointerData.shape,
                            g_16_stEventQueuePointerData.frame);
    for (y = 0; y < SDL_FRAME_HEIGHT; y++) {
        for (x = 0; x < SDL_FRAME_WIDTH; x++) {
            if (g_abHiResCheckFrame[y * SDL_FRAME_WIDTH + x] != 0)
                SetHiResBlock(x, y, pixels[y * SDL_FRAME_WIDTH + x]);
        }
    }
}

/* Keeps the recorded glyphs the frame still shows and forgets the others. */
static void CheckHiResGlyphs(HiResGlyphList *list)
{
    unsigned int index;

    for (index = 0; index < list->count; index++) {
        if (!HiResGlyphStillShown(&list->glyphs[index], g_abHiResCheckFrame))
            list->glyphs[index].width = 0;
    }
    SweepHiResGlyphs(list);
}

/* Paints the cells of text on a background of one colour on the layer at
 * double size, over the game's letters. Transparent text paints nothing: its
 * letters leave the frame instead (SdlEraseHiResGlyphInk), and what is behind
 * them, the enhanced renderer's ships included, shows there (#82). */
static void DrawHiResBackgrounds(const HiResGlyphList *list)
{
    const HiResGlyph *glyph;
    unsigned int index;
    int row;
    int column;

    for (index = 0; index < list->count; index++) {
        glyph = &list->glyphs[index];
        if (glyph->background == 0xff)
            continue;
        for (row = 0; row < glyph->height * SDL_HIRES_SCALE; row++) {
            for (column = 0; column < glyph->width * SDL_HIRES_SCALE;
                 column++)
                SetHiResPixel(glyph->x * SDL_HIRES_SCALE + column,
                              glyph->y * SDL_HIRES_SCALE + row,
                              glyph->background);
        }
    }
}

/* Draws a run of count adjacent glyphs on the layer in the hi-res font's own
 * spacing, centred when the game centred it. */
static void DrawHiResRun(const HiResGlyph *run, unsigned int count)
{
    const HiResGlyph *glyph;
    const unsigned char *bitmap;
    const unsigned char *font;
    size_t fontSize;
    unsigned int index;
    unsigned char value;
    unsigned char fontInk;
    unsigned char fontBackground;
    int width;
    int height;
    int left;
    int top;
    int total;
    int overflow;
    int lead;
    int row;
    int column;

    /* A run's cells share their height, and so their font. */
    font = HiResFontFor(run[0].height, &fontSize);
    if (font == 0)
        return;
    fontInk = font[2];
    fontBackground = font[3];
    total = 0;
    for (index = 0; index < count; index++) {
        if (FindHiResGlyph(font, fontSize, run[index].character, &width,
                           &height) != 0)
            total += width;
    }
    left = run[0].x * SDL_HIRES_SCALE;
    overflow = total -
        ((run[count - 1].x + run[count - 1].width) * SDL_HIRES_SCALE - left);
    if (run[0].centered) {
        left -= overflow / 2;
        overflow = 0;
    } else if (overflow > 0) {
        bitmap = FindHiResGlyph(font, fontSize, run[0].character, &width,
                                &height);
        lead = bitmap != 0
            ? HiResLeadingBlank(bitmap, width, height, fontBackground)
            : 0;
        if (lead > overflow)
            lead = overflow;
        left -= lead;
        overflow -= lead;
    }
    for (index = 0; index < count; index++) {
        glyph = &run[index];
        bitmap = FindHiResGlyph(font, fontSize, glyph->character, &width,
                                &height);
        if (bitmap == 0)
            continue;
        if (overflow > 0 && index > 0 &&
            HiResLeadingBlank(bitmap, width, height, fontBackground) >= 2) {
            left--;
            overflow--;
        }
        top = glyph->y * SDL_HIRES_SCALE;
        if (height < glyph->height * SDL_HIRES_SCALE)
            top += (glyph->height * SDL_HIRES_SCALE - height) / 2;
        for (row = 0; row < height; row++) {
            for (column = 0; column < width; column++) {
                value = bitmap[row * width + column];
                if (value == 0xff || value == fontBackground)
                    continue;
                SetHiResPixel(left + column, top + row,
                              value == fontInk ? glyph->colour : value);
            }
        }
        left += width;
    }
}

/* Draws again, above the hi-res letters, what the game drew over their
 * cells: the pixels of a shown glyph's cell that changed since it drew it.
 * What changes behind transparent text shows through it instead. */
static void DrawHiResCovers(const HiResGlyphList *list)
{
    const HiResGlyph *glyph;
    unsigned char value;
    unsigned int index;
    int pixel;

    for (index = 0; index < list->count; index++) {
        glyph = &list->glyphs[index];
        if (glyph->background == 0xff)
            continue;
        for (pixel = 0; pixel < glyph->width * glyph->height; pixel++) {
            value = HiResCellPixel(glyph, g_abHiResCheckFrame, pixel);
            if (value != glyph->after[pixel])
                SetHiResBlock(glyph->x + pixel % glyph->width,
                              glyph->y + pixel / glyph->width, value);
        }
    }
}

/* The end of the run of glyphs that starts at first: cells of one height,
 * side by side on a row. The list is in reading order. */
static unsigned int HiResRunEnd(const HiResGlyphList *list, unsigned int first)
{
    const HiResGlyph *glyphs = list->glyphs;
    unsigned int last;

    last = first + 1;
    while (last < list->count && glyphs[last].y == glyphs[last - 1].y &&
           glyphs[last].height == glyphs[last - 1].height &&
           glyphs[last].x == glyphs[last - 1].x + glyphs[last - 1].width)
        last++;
    return last;
}

/* Drops the glyphs the frame no longer shows and paints the others on the
 * layer: the cells' backgrounds, then the glyphs, run by run, and what the
 * game drew over them. */
void SdlBuildHiResHudLayer(const unsigned char *pixels)
{
    unsigned int first;
    unsigned int last;

    g_bHiResLayerVisible = 0;
    if (!SdlHiResHudFontsActive()) {
        ForgetHiResGlyphs();
        return;
    }
    SdlCopyFrameWithoutMouse(g_abHiResCheckFrame, pixels);
    CheckHiResGlyphs(&g_stHiResGlyphs);
    if (g_stHiResGlyphs.count == 0)
        return;
    memset(g_abHiResLayer, 0, sizeof(g_abHiResLayer));
    DrawHiResBackgrounds(&g_stHiResGlyphs);
    qsort(g_stHiResGlyphs.glyphs, g_stHiResGlyphs.count, sizeof(HiResGlyph),
          CompareHiResGlyphs);
    for (first = 0; first < g_stHiResGlyphs.count; first = last) {
        last = HiResRunEnd(&g_stHiResGlyphs, first);
        DrawHiResRun(&g_stHiResGlyphs.glyphs[first], last - first);
    }
    DrawHiResCovers(&g_stHiResGlyphs);
    CompositeHiResMouseCursor(pixels);
    g_bHiResLayerVisible = 1;
    g_bHiResLayerDirty = 1;
}

/* The layer to draw over the frame, or NULL when no letter is shown; changed
 * is 1 when it differs from the one last taken. */
const unsigned char *SdlTakeHiResHudLayer(int *changed)
{
    if (!g_bHiResLayerVisible)
        return 0;
    *changed = g_bHiResLayerDirty;
    g_bHiResLayerDirty = 0;
    return g_abHiResLayer;
}

/* The frame for the GPU, after SdlBuildHiResHudLayer: where the layer redraws
 * a transparent letter, the cell shows again what it did before the game's
 * letter was drawn. */
void SdlEraseHiResGlyphInk(unsigned char *frame)
{
    const HiResGlyph *glyph;
    unsigned int index;
    int pixel;

    if (!g_bHiResLayerVisible || frame == 0)
        return;
    for (index = 0; index < g_stHiResGlyphs.count; index++) {
        glyph = &g_stHiResGlyphs.glyphs[index];
        if (glyph->background != 0xff)
            continue;
        for (pixel = 0; pixel < glyph->width * glyph->height; pixel++) {
            if (HiResGlyphInk(glyph, pixel))
                frame[(glyph->y + pixel / glyph->width) * SDL_FRAME_WIDTH +
                      glyph->x + pixel % glyph->width] = glyph->before[pixel];
        }
    }
}
