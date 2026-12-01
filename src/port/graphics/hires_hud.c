/* Hi-res HUD text (wc1-re issue 29): in flight, the enhanced renderer shows
 * the HUD's text at twice the resolution, in FONTS.FNT's conversation font.
 *
 * The game still draws all its text at 320x200. DrawFontGlyph records each
 * letter as it draws it: the cell, the character, its colour and the cell's
 * pixels before and after. Letters drawn off screen follow the copy that puts
 * them on the screen. At each present, the letters the frame still shows are
 * drawn again on a 640x400 layer over their cells' backgrounds, with the mouse
 * cursor above them, and gl_renderer.c draws the layer over the frame. */
#include "game.h"

#include "video_internal.h"

#include <stdlib.h>
#include <string.h>

#define HIRES_HUD_GLYPH_CAPACITY 1024
/* Text drawn off screen, such as the nav map's labels, until it is copied. */
#define HIRES_HUD_OFFSCREEN_GLYPH_CAPACITY 512
#define HIRES_HUD_CELL_WIDTH 16
#define HIRES_HUD_CELL_HEIGHT 8
#define HIRES_HUD_TEXT_FONT 0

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
static HiResGlyph g_aHiResGlyphs[HIRES_HUD_GLYPH_CAPACITY];
static unsigned int g_nHiResGlyphCount;
static HiResGlyph g_aHiResOffscreenGlyphs[HIRES_HUD_OFFSCREEN_GLYPH_CAPACITY];
static unsigned int g_nHiResOffscreenGlyphCount;
static HiResGlyph g_stPendingHiResGlyph;
static int g_bHiResGlyphPending;

/* Keep a private copy, loaded through the same patched/translated packet
 * path as the game's fonts. Its lifetime does not depend on scene fonts. */
static int LoadHiResFont(void)
{
    static const char *const candidates[2] = {"FONTS.FNT", "GAMEDAT/FONTS.FNT"};
    short savedError;
    long size;
    size_t index;

    if (g_pHiResFont != 0)
        return 1;
    if (g_bHiResFontUnavailable)
        return 0;
    g_bHiResFontUnavailable = 1;
    savedError = g_nPacketError;
    for (index = 0; index < SDL_arraysize(candidates); index++) {
        size = GetNamedPacketSize(candidates[index], HIRES_HUD_TEXT_FONT);
        if (size < 772 || size > 65535)
            continue;
        g_pHiResFont = malloc((size_t)size);
        if (g_pHiResFont == 0)
            continue;
        if (LoadNamedPacket(candidates[index], HIRES_HUD_TEXT_FONT,
                            g_pHiResFont, 0, 0, 0) != 0) {
            g_nHiResFontSize = (size_t)size;
            g_bHiResFontUnavailable = 0;
            break;
        }
        free(g_pHiResFont);
        g_pHiResFont = 0;
    }
    g_nPacketError = savedError;
    return g_pHiResFont != 0;
}

/* A catalog change must discard both the cached font and recorded glyphs.
 * Keep the user's option, so the next draw loads the newly selected font. */
void SdlResetHiResHudFont(void)
{
    free(g_pHiResFont);
    g_pHiResFont = 0;
    g_nHiResFontSize = 0;
    g_bHiResFontUnavailable = 0;
    g_nHiResGlyphCount = 0;
    g_nHiResOffscreenGlyphCount = 0;
    g_bHiResGlyphPending = 0;
    g_bHiResLayerVisible = 0;
}

/* The hi-res font's bitmap of a character, or NULL when it has none. */
static const unsigned char *FindHiResGlyph(unsigned char character,
                                           int *width, int *height)
{
    const unsigned char *data = g_pHiResFont;
    size_t offset;
    size_t pixel;

    if (data == 0)
        return 0;
    *width = data[4 + character];
    *height = data[0] | (data[1] << 8);
    offset = (size_t)data[0x104 + character] |
             ((size_t)data[0x204 + character] << 8);
    if (*width == 0 || *height <= 0 || offset < 772 ||
        offset + (size_t)*width * (size_t)*height > g_nHiResFontSize)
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
    if (!g_bHiResHudFonts) {
        g_nHiResGlyphCount = 0;
        g_nHiResOffscreenGlyphCount = 0;
    }
}

static int SdlHiResHudFontsActive(void)
{
    return g_bHiResHudFonts && SdlGlOverlayReady() &&
        g_1_bSpaceFlightActive != 0;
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
    const HiResGlyph *recorded;
    const unsigned char *screen;
    unsigned int count;
    unsigned int index;
    unsigned int kept;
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
            kept = 0;
            for (index = 0; index < g_nHiResGlyphCount; index++) {
                if (g_aHiResGlyphs[index].height != 8)
                    g_aHiResGlyphs[kept++] = g_aHiResGlyphs[index];
            }
            g_nHiResGlyphCount = kept;
            return 0;
        }
    }
    if (!LoadHiResFont() ||
        FindHiResGlyph(character, &hiResWidth, &hiResHeight) == 0)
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
        recorded = view->pixels == screen ? g_aHiResGlyphs : g_aHiResOffscreenGlyphs;
        count = view->pixels == screen ? g_nHiResGlyphCount : g_nHiResOffscreenGlyphCount;
        for (index = 0; index < count; index++) {
            previous = &recorded[index];
            if (previous->buffer != glyph->buffer || previous->stride != glyph->stride ||
                previous->x != glyph->x || previous->y != glyph->y ||
                previous->width != width || previous->height != height ||
                previous->character != character || previous->background != 0xff)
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

/* Keeps a glyph in a list, replacing one recorded at the same place. A full
 * list starts over: text still shown is recorded again when next drawn, and
 * until then it simply shows in the game's own font. */
static void StoreHiResGlyph(HiResGlyph *glyphs, unsigned int *count,
                            unsigned int capacity, const HiResGlyph *glyph)
{
    unsigned int index;

    for (index = 0; index < *count; index++) {
        if (glyphs[index].buffer == glyph->buffer &&
            glyphs[index].x == glyph->x && glyphs[index].y == glyph->y)
            break;
    }
    if (index == *count) {
        if (*count == capacity)
            *count = index = 0;
        (*count)++;
    }
    glyphs[index] = *glyph;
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
    if (glyph->buffer == g_101_stScrViewInfo.pixels)
        StoreHiResGlyph(g_aHiResGlyphs, &g_nHiResGlyphCount,
                        HIRES_HUD_GLYPH_CAPACITY, glyph);
    else
        StoreHiResGlyph(g_aHiResOffscreenGlyphs, &g_nHiResOffscreenGlyphCount,
                        HIRES_HUD_OFFSCREEN_GLYPH_CAPACITY, glyph);
}

/* After CopyViewportContents copied an off-screen buffer to the screen: the
 * glyphs it still shows there follow it; the others are forgotten. */
void SdlCopyHiResGlyphs(const Viewport *source, const Viewport *destination)
{
    const unsigned char *screen;
    HiResGlyph copied;
    const HiResGlyph *glyph;
    long stride;
    unsigned int index;
    unsigned int kept;
    int inside;
    int x;
    int y;

    screen = g_101_stScrViewInfo.pixels;
    if (!SdlHiResHudFontsActive() || source == 0 || destination == 0 ||
        screen == 0 || destination->pixels != screen ||
        source->pixels == screen || source->rowOffsets == 0 ||
        source->top < 0 || source->top >= source->bottom ||
        g_nHiResOffscreenGlyphCount == 0)
        return;
    stride = (long)source->rowOffsets[source->top + 1] -
             source->rowOffsets[source->top];
    kept = 0;
    for (index = 0; index < g_nHiResOffscreenGlyphCount; index++) {
        glyph = &g_aHiResOffscreenGlyphs[index];
        inside = glyph->buffer == source->pixels && glyph->stride == stride &&
            glyph->x >= source->left && glyph->y >= source->top &&
            glyph->x + glyph->width - 1 <= source->right &&
            glyph->y + glyph->height - 1 <= source->bottom;
        if (inside && !HiResGlyphMatches(glyph, source->pixels, stride,
                                         glyph->x, glyph->y))
            continue;
        if (kept != index)
            g_aHiResOffscreenGlyphs[kept] = *glyph;
        glyph = &g_aHiResOffscreenGlyphs[kept++];
        if (!inside)
            continue;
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
        StoreHiResGlyph(g_aHiResGlyphs, &g_nHiResGlyphCount,
                        HIRES_HUD_GLYPH_CAPACITY, &copied);
    }
    g_nHiResOffscreenGlyphCount = kept;
}

static int HiResGlyphStillShown(const HiResGlyph *glyph,
                                const unsigned char *frame)
{
    return HiResGlyphMatches(glyph, frame, SDL_FRAME_WIDTH, glyph->x,
                             glyph->y);
}

/* The hi-res font keeps its letter spacing in each glyph's leading columns. */
static int HiResLeadingBlank(const unsigned char *bitmap, int width,
                             int height)
{
    int column;
    int row;
    unsigned char value;

    for (column = 0; column < width; column++) {
        for (row = 0; row < height; row++) {
            value = bitmap[row * width + column];
            if (value != 0xff && value != g_pHiResFont[3])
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

/* Copy the drawn cursor above the text at twice its size, masked by the
 * cursor's restore spans. */
static void CompositeHiResMouseCursor(const unsigned char *pixels)
{
    unsigned char coverage[sizeof(g_abInputCursorBehind)];
    Viewport viewport;
    int x;
    int y;
    int column;
    int row;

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
            if (g_abHiResCheckFrame[y * SDL_FRAME_WIDTH + x] == 0)
                continue;
            for (row = 0; row < SDL_HIRES_SCALE; row++) {
                for (column = 0; column < SDL_HIRES_SCALE; column++)
                    SetHiResPixel(x * SDL_HIRES_SCALE + column,
                                  y * SDL_HIRES_SCALE + row,
                                  pixels[y * SDL_FRAME_WIDTH + x]);
            }
        }
    }
}

/* Keeps the recorded glyphs the frame still shows and forgets the others. */
static void CheckHiResGlyphs(void)
{
    unsigned int index;
    unsigned int kept;

    kept = 0;
    for (index = 0; index < g_nHiResGlyphCount; index++) {
        if (HiResGlyphStillShown(&g_aHiResGlyphs[index],
                                 g_abHiResCheckFrame))
            g_aHiResGlyphs[kept++] = g_aHiResGlyphs[index];
    }
    g_nHiResGlyphCount = kept;
}

/* Paints each glyph's cell on the layer at double size: its background
 * colour, or what the cell showed before the letter. */
static void DrawHiResBackgrounds(void)
{
    const HiResGlyph *glyph;
    unsigned int index;
    unsigned char value;
    int row;
    int column;

    for (index = 0; index < g_nHiResGlyphCount; index++) {
        glyph = &g_aHiResGlyphs[index];
        for (row = 0; row < glyph->height * SDL_HIRES_SCALE; row++) {
            for (column = 0; column < glyph->width * SDL_HIRES_SCALE;
                 column++) {
                value = glyph->background != 0xff
                    ? glyph->background
                    : glyph->before[(row / SDL_HIRES_SCALE) * glyph->width +
                                    column / SDL_HIRES_SCALE];
                SetHiResPixel(glyph->x * SDL_HIRES_SCALE + column,
                              glyph->y * SDL_HIRES_SCALE + row, value);
            }
        }
    }
}

/* Draws a run of adjacent glyphs, first to last, on the layer in the hi-res
 * font's own spacing, centred when the game centred it. */
static void DrawHiResRun(unsigned int first, unsigned int last)
{
    const HiResGlyph *glyph;
    const unsigned char *bitmap;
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

    total = 0;
    for (index = first; index < last; index++) {
        if (FindHiResGlyph(g_aHiResGlyphs[index].character, &width,
                           &height) != 0)
            total += width;
    }
    left = g_aHiResGlyphs[first].x * SDL_HIRES_SCALE;
    overflow = total -
        ((g_aHiResGlyphs[last - 1].x + g_aHiResGlyphs[last - 1].width) *
             SDL_HIRES_SCALE - left);
    if (g_aHiResGlyphs[first].centered) {
        left -= overflow / 2;
        overflow = 0;
    } else if (overflow > 0) {
        bitmap = FindHiResGlyph(g_aHiResGlyphs[first].character, &width,
                                &height);
        lead = bitmap != 0 ? HiResLeadingBlank(bitmap, width, height) : 0;
        if (lead > overflow)
            lead = overflow;
        left -= lead;
        overflow -= lead;
    }
    for (index = first; index < last; index++) {
        glyph = &g_aHiResGlyphs[index];
        bitmap = FindHiResGlyph(glyph->character, &width, &height);
        if (bitmap == 0)
            continue;
        fontInk = g_pHiResFont[2];
        fontBackground = g_pHiResFont[3];
        if (overflow > 0 && index > first &&
            HiResLeadingBlank(bitmap, width, height) >= 2) {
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

/* Drops the glyphs the frame no longer shows and paints the others on the
 * layer: the cells' backgrounds, then the glyphs, run by run. */
void SdlBuildHiResHudLayer(const unsigned char *pixels)
{
    unsigned int first;
    unsigned int last;

    g_bHiResLayerVisible = 0;
    if (!SdlHiResHudFontsActive()) {
        g_nHiResGlyphCount = 0;
        g_nHiResOffscreenGlyphCount = 0;
        return;
    }
    SdlCopyFrameWithoutMouse(g_abHiResCheckFrame, pixels);
    CheckHiResGlyphs();
    if (g_nHiResGlyphCount == 0)
        return;
    memset(g_abHiResLayer, 0, sizeof(g_abHiResLayer));
    DrawHiResBackgrounds();
    qsort(g_aHiResGlyphs, g_nHiResGlyphCount, sizeof(g_aHiResGlyphs[0]),
          CompareHiResGlyphs);
    for (first = 0; first < g_nHiResGlyphCount; first = last) {
        last = first + 1;
        while (last < g_nHiResGlyphCount &&
               g_aHiResGlyphs[last].y == g_aHiResGlyphs[last - 1].y &&
               g_aHiResGlyphs[last].height == g_aHiResGlyphs[last - 1].height &&
               g_aHiResGlyphs[last].x ==
                   g_aHiResGlyphs[last - 1].x + g_aHiResGlyphs[last - 1].width)
            last++;
        DrawHiResRun(first, last);
    }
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
