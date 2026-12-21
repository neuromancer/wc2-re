/* Screenshots: the picture as presented goes to a PNG in the screenshots
 * folder, named as ScummVM names its own, and a line in
 * the game's 8-row font says so for two seconds, drawn on a copy of the
 * frame. The renderers save the picture before drawing that line, so neither
 * the game nor any screenshot sees it. The co-op session's wait note is drawn
 * the same way, a third of the way down: in flight, over the view. */
#include "game.h"

#include "video_internal.h"
#include "sdl2-re/png.h"
#include "graphics/screenshot.h"
#include "sdl2-re/folders.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SDL_SCREENSHOT_MESSAGE_TICKS 2000
#define SDL_SCREENSHOT_LIMIT 100000
/* FONTS.FNT's 8-row font. */
#define SDL_SCREENSHOT_FONT 1

#ifdef _WIN32
#define SDL_PATH_SEPARATOR "\\"
#else
#define SDL_PATH_SEPARATOR "/"
#endif

static int g_bScreenshotRequested;
static char g_szScreenshotMessage[64];
static Uint32 g_dwScreenshotMessageEnd;
/* Whether the frame last shown carried the message. */
static int g_bScreenshotMessageShown;
static char g_szWaitNote[64];
/* The wait note the frame last shown carried. */
static char g_szWaitNoteShown[64];
static unsigned char g_abScreenshotFrame[SDL_FRAME_WIDTH * SDL_FRAME_HEIGHT];
/* The game loads its fonts screen by screen; the message keeps its own. */
static unsigned char *g_pScreenshotFont;
static size_t g_nScreenshotFontSize;

void SdlRequestScreenshot(void)
{
    g_bScreenshotRequested = 1;
}

int SdlScreenshotRequested(void)
{
    return g_bScreenshotRequested;
}

static int ScreenshotFileExists(const char *path)
{
    SDL_RWops *file;

    file = SDL_RWFromFile(path, "rb");
    if (file == 0)
        return 0;
    SDL_RWclose(file);
    return 1;
}

void SdlSaveScreenshot(const unsigned char *pixels, int width, int height,
                       int bottomUp)
{
    char folder[1024];
    char path[1200];
    char name[32];
    int number;
    ptrdiff_t stride = (ptrdiff_t)width * 3;

    g_bScreenshotRequested = 0;
    SdlGetScreenshotFolder("Wing Commander Screenshots", folder, sizeof(folder));
    /* The first free number, as ScummVM takes it, after the game's name. */
    for (number = 1; number < SDL_SCREENSHOT_LIMIT; number++) {
        SDL_snprintf(name, sizeof(name), "wc2-%05d.png", number);
        SDL_snprintf(path, sizeof(path), "%s%s%s", folder,
                     folder[0] != 0 ? SDL_PATH_SEPARATOR : "", name);
        if (!ScreenshotFileExists(path))
            break;
    }
    if (bottomUp && pixels != NULL && height > 0) {
        pixels += stride * (height - 1);
        stride = -stride;
    }
    if (number < SDL_SCREENSHOT_LIMIT &&
        SdlWritePng(path, pixels, width, height, 3, stride)) {
        SDL_snprintf(g_szScreenshotMessage, sizeof(g_szScreenshotMessage),
                     "Saved screenshot '%s'", name);
        fprintf(stderr, "Saved screenshot %s\n", path);
    } else {
        SDL_snprintf(g_szScreenshotMessage, sizeof(g_szScreenshotMessage),
                     "Could not save screenshot");
        fprintf(stderr, "Could not save screenshot %s\n", path);
    }
    if (g_pScreenshotFont == 0)
        g_pScreenshotFont =
            SdlLoadFontCopy(SDL_SCREENSHOT_FONT, &g_nScreenshotFontSize);
    g_dwScreenshotMessageEnd = SDL_GetTicks() + SDL_SCREENSHOT_MESSAGE_TICKS;
}

void SdlSaveRendererScreenshot(SDL_Renderer *renderer, const SDL_Rect *area)
{
    unsigned char *pixels;

    pixels = malloc((size_t)area->w * area->h * 3);
    if (pixels != 0 &&
        SDL_RenderReadPixels(renderer, area, SDL_PIXELFORMAT_RGB24, pixels,
                             area->w * 3) != 0) {
        free(pixels);
        pixels = 0;
    }
    SdlSaveScreenshot(pixels, area->w, area->h, 0);
    free(pixels);
}

static int ScreenshotMessageUp(void)
{
    return g_szScreenshotMessage[0] != 0 &&
        !SDL_TICKS_PASSED(SDL_GetTicks(), g_dwScreenshotMessageEnd);
}

/* The palette's lightest entry, or its darkest; each entry is B, G, R and
 * an unused byte. */
static unsigned char ScreenshotPaletteExtreme(const unsigned char *palette,
                                              int lightest)
{
    int best;
    int bestLuma;
    int index;
    int luma;

    best = 0;
    bestLuma = lightest ? -1 : 0x7fffffff;
    for (index = 0; index < 256; index++) {
        luma = palette[index * 4 + 2] * 2 + palette[index * 4 + 1] * 5 +
               palette[index * 4];
        if (lightest ? luma > bestLuma : luma < bestLuma) {
            best = index;
            bestLuma = luma;
        }
    }
    return (unsigned char)best;
}

/* Draws text at (x, y) of the frame in one colour, in the message's font,
 * laid out as FONTS.FNT's: the height, the ink and background colours, the
 * widths, the offsets' low and high bytes, then the bitmaps. */
static void DrawScreenshotText(unsigned char *frame, const char *text, int x,
                               int y, unsigned char colour)
{
    const unsigned char *font;
    const unsigned char *glyph;
    unsigned char character;
    unsigned char value;
    size_t offset;
    int column;
    int height;
    int row;
    int width;

    font = g_pScreenshotFont;
    height = font[0] | font[1] << 8;
    for (; *text != 0; text++) {
        character = (unsigned char)*text;
        width = font[4 + character];
        offset = (size_t)font[0x104 + character] |
                 (size_t)font[0x204 + character] << 8;
        if (offset < 772 ||
            offset + (size_t)width * height > g_nScreenshotFontSize) {
            x += width;
            continue;
        }
        glyph = font + offset;
        for (row = 0; row < height; row++) {
            for (column = 0; column < width; column++) {
                value = glyph[row * width + column];
                if (value == 0xff || value == font[3] || x + column < 0 ||
                    x + column >= SDL_FRAME_WIDTH || y + row < 0 ||
                    y + row >= SDL_FRAME_HEIGHT)
                    continue;
                frame[(y + row) * SDL_FRAME_WIDTH + x + column] = colour;
            }
        }
        x += width;
    }
}

/* Draws text centred at row y of the copy of the frame, lightest on a
   shadow in the darkest, to read on any palette. */
static void DrawScreenshotLine(const unsigned char *font,
                               const unsigned char *palette, const char *text,
                               int y)
{
    const char *character;
    int width;
    int x;

    width = 0;
    for (character = text; *character != 0; character++)
        width += font[4 + (unsigned char)*character];
    x = (SDL_FRAME_WIDTH - width) / 2;
    DrawScreenshotText(g_abScreenshotFrame, text, x + 1, y + 1,
                       ScreenshotPaletteExtreme(palette, 0));
    DrawScreenshotText(g_abScreenshotFrame, text, x, y,
                       ScreenshotPaletteExtreme(palette, 1));
}

const unsigned char *SdlScreenshotFrame(const unsigned char *pixels,
                                        const unsigned char *palette)
{
    const unsigned char *font;
    int height;

    g_bScreenshotMessageShown = ScreenshotMessageUp();
    SDL_strlcpy(g_szWaitNoteShown, g_szWaitNote, sizeof(g_szWaitNoteShown));
    font = g_pScreenshotFont;
    if ((!g_bScreenshotMessageShown && g_szWaitNote[0] == 0) || font == 0 ||
        pixels == 0 || palette == 0)
        return pixels;
    height = font[0] | font[1] << 8;
    if (height < 1 || height > 16)
        return pixels;
    memcpy(g_abScreenshotFrame, pixels, sizeof(g_abScreenshotFrame));
    if (g_bScreenshotMessageShown)
        DrawScreenshotLine(font, palette, g_szScreenshotMessage, 2);
    if (g_szWaitNote[0] != 0)
        DrawScreenshotLine(font, palette, g_szWaitNote,
                           SDL_FRAME_HEIGHT / 3 - height / 2);
    return g_abScreenshotFrame;
}

int SdlScreenshotMessageChanged(void)
{
    return g_bScreenshotMessageShown != ScreenshotMessageUp() ||
        strcmp(g_szWaitNoteShown, g_szWaitNote) != 0;
}

void SdlShowWaitNote(const char *text)
{
    SDL_strlcpy(g_szWaitNote, text != 0 ? text : "", sizeof(g_szWaitNote));
    if (g_szWaitNote[0] != 0 && g_pScreenshotFont == 0)
        g_pScreenshotFont =
            SdlLoadFontCopy(SDL_SCREENSHOT_FONT, &g_nScreenshotFontSize);
}
