/* FM Towns Japanese text, after wc1-re's: Shift-JIS drawn in the Misaki
 * font, which stands in for the machine's font ROM. A full-width glyph takes
 * eight pixels and a half-width one four, with ten between lines. The text
 * itself stays in the user's files. */
#include "game.h"

#include "game/towns_text.h"

#include <string.h>

#define SDL_TOWNS_LINE_HEIGHT 10
/* WC2.EXP F2.1's mouth patterns: four pointers, to 82, 60, 41 and 20 letters
 * of one sentence, then a short pattern and a shorter one. */
#define SDL_TOWNS_MOUTH_PATTERNS 0x422b0
#define SDL_TOWNS_MOUTH_SHORT 0x423c4
#define SDL_TOWNS_MOUTH_SHORTEST 0x423c0
/* Its names: 0x91 pairs of pointers, English then Japanese, and a pointer to
 * the name of one it does not list. */
#define SDL_TOWNS_NAMES 0x43780
#define SDL_TOWNS_NAME_COUNT 0x91
#define SDL_TOWNS_UNLISTED_NAME 0x43778

extern const unsigned char abTownsFont[];

/* Its English texts that Japanese replaces, by address: the English, then
 * the Japanese. */
static const unsigned int g_aSdlTownsTexts[][2] = {
    { 0x4370c, 0x43704 }, /* OUT OF RANGE */
    { 0x43728, 0x4371c }  /* ITTS ENGAGED */
};

static unsigned char g_bSdlTownsPendingLead;
static TextContext *g_pSdlTownsPendingContext;
static short g_nSdlTownsPendingX;
static short g_nSdlTownsPendingY;

static int SdlTownsLead(unsigned char value)
{
    return (value >= 0x81 && value <= 0x9f) || (value >= 0xe0 && value <= 0xef);
}

/* The Towns text writes '#' and '*' for the second bytes '[' and ']'. */
static int SdlTownsTrail(unsigned char value)
{
    return (value >= 0x40 && value <= 0xfc && value != 0x7f) ||
        value == '#' || value == '*';
}

/* The next character's glyph: single bytes first, then the 94x94 JIS grid.
 * Its width is four pixels or eight. */
static unsigned int SdlTownsGlyph(const unsigned char **text, int *width)
{
    unsigned int first = *(*text)++;
    unsigned int second;
    unsigned int row;
    unsigned int column;

    *width = 4;
    if (!SdlTownsLead((unsigned char)first))
        return first;
    *width = 8;
    /* A stand-in glyph that never swallows a newline or the end. */
    if (!SdlTownsTrail(**text))
        return 0;
    second = *(*text)++;
    if (second == '#')
        second = '[';
    else if (second == '*')
        second = ']';
    row = (first - (first < 0xa0 ? 0x81 : 0xc1)) * 2;
    if (second >= 0x9f) {
        row++;
        column = second - 0x9f;
    } else {
        column = second - (second < 0x7f ? 0x40 : 0x41);
    }
    return 256 + row * 94 + column;
}

/* As DrawFontGlyph: a background of 0xff is transparent, and a flagged first
 * row starts at the viewport's pixels. */
static void SdlDrawTownsGlyph(unsigned int glyph, int width)
{
    TextContext *context = g_29_pCurrentTextContext;
    Viewport *viewport = context->viewport;
    int x;
    int y;

    for (y = 0; y < 8; y++) {
        int targetY = context->cursorY + y;
        unsigned int offset;

        if (targetY < viewport->top || targetY > viewport->bottom)
            continue;
        offset = viewport->rowOffsets[targetY];
        if (targetY == viewport->top && (offset & 0x8000) != 0)
            offset = 0;
        for (x = 0; x < width; x++) {
            int targetX = context->cursorX + x;
            unsigned char colour =
                (abTownsFont[glyph * 8 + y] & (0x80 >> x)) != 0 ?
                    context->colour : context->backgroundColour;

            if (targetX >= viewport->left && targetX <= viewport->right &&
                colour != 0xff)
                viewport->pixels[offset + targetX] = colour;
        }
    }
    context->cursorX = (short)(context->cursorX + width);
}

int SdlTownsJapaneseText(const char *text)
{
    if (!SdlUsingTownsJapanese() || text == 0)
        return 0;
    for (; *text != 0; text++) {
        if ((unsigned char)*text >= 0x80)
            return 1;
    }
    return 0;
}

int SdlMeasureTownsText(const char *text)
{
    const unsigned char *cursor = (const unsigned char *)text;
    int width = 0;
    int widest = 0;
    int glyphWidth;

    if (!SdlTownsJapaneseText(text))
        return -1;
    while (*cursor != 0) {
        if (*cursor == '\n' || *cursor == '\r') {
            if (width > widest)
                widest = width;
            width = 0;
            cursor++;
            continue;
        }
        SdlTownsGlyph(&cursor, &glyphWidth);
        if (width + glyphWidth >= 320)
            break;
        width += glyphWidth;
    }
    return width > widest ? width : widest;
}

/* Japanese has no spaces to break at: a line ends where the next character
 * would cross the viewport's right edge. */
int SdlDrawTownsText(const char *text, int origin)
{
    const unsigned char *cursor = (const unsigned char *)text;
    TextContext *context = g_29_pCurrentTextContext;
    Viewport *viewport;

    g_bSdlTownsPendingLead = 0;
    if (context == 0 || !SdlTownsJapaneseText(text))
        return 0;
    viewport = context->viewport;
    while (*cursor != 0 && context->cursorY <= viewport->bottom) {
        const unsigned char *start = cursor;
        int width = 0;
        int glyphWidth;

        while (*cursor != 0 && *cursor != '\n' && *cursor != '\r') {
            const unsigned char *next = cursor;

            SdlTownsGlyph(&next, &glyphWidth);
            if (width != 0 && origin + width + glyphWidth > viewport->right + 1)
                break;
            width += glyphWidth;
            cursor = next;
        }
        context->cursorX = (short)(context->alignment == 2 ?
            viewport->left + (viewport->right - viewport->left + 1 - width) / 2 :
            context->alignment == 1 ? viewport->right + 1 - width : origin);
        while (start < cursor) {
            unsigned int glyph = SdlTownsGlyph(&start, &glyphWidth);

            SdlDrawTownsGlyph(glyph, glyphWidth);
        }
        if (*cursor != 0) {
            if (*cursor == '\r')
                cursor++;
            if (*cursor == '\n')
                cursor++;
            context->cursorY = (short)(context->cursorY + SDL_TOWNS_LINE_HEIGHT);
            origin = viewport->left;
        }
    }
    return 1;
}

/* A character's two bytes arrive in two calls: the first waits for the
 * second at the same place in the same context. */
int SdlDrawTownsCharacter(unsigned char character)
{
    TextContext *context = g_29_pCurrentTextContext;
    int width;

    if (!SdlUsingTownsJapanese() || context == 0)
        return 0;
    if (g_bSdlTownsPendingLead != 0) {
        unsigned char pair[3];
        const unsigned char *cursor = pair;

        pair[0] = g_bSdlTownsPendingLead;
        pair[1] = character;
        pair[2] = 0;
        g_bSdlTownsPendingLead = 0;
        if (context == g_pSdlTownsPendingContext &&
            context->cursorX == g_nSdlTownsPendingX &&
            context->cursorY == g_nSdlTownsPendingY &&
            SdlTownsTrail(character)) {
            SdlDrawTownsGlyph(SdlTownsGlyph(&cursor, &width), width);
            return 1;
        }
    }
    if (SdlTownsLead(character)) {
        g_bSdlTownsPendingLead = character;
        g_pSdlTownsPendingContext = context;
        g_nSdlTownsPendingX = context->cursorX;
        g_nSdlTownsPendingY = context->cursorY;
        return 1;
    }
    if (character >= 0x80) {
        SdlDrawTownsGlyph(character, 4);
        return 1;
    }
    return 0;
}

int SdlTownsTextSpan(const unsigned char *source, unsigned char *token)
{
    static const char names[] = "NCKLF";
    const char *name;

    *token = 0;
    if (SdlTownsLead(source[0]) && SdlTownsTrail(source[1]))
        return 2;
    if (source[0] == '$' && source[1] != 0 &&
        (name = strchr(names, source[1])) != 0) {
        *token = (unsigned char)(0x85 + (name - names));
        return 2;
    }
    return 1;
}

/* The Towns release does not read Japanese for the mouth (WC2.EXP 0x5f46c):
 * a voiced line takes the longest pattern, any other the one its length in
 * bytes picks. Each pattern's letters then pick frames as English ones do. */
char *SdlCutsceneMouthText(char *text)
{
    unsigned int address;
    size_t length;
    const char *pattern;

    if (!SdlUsingTownsJapanese() || text == 0)
        return text;
    length = strlen(text);
    if ((g_bSpeechEnabledFlag != 0 && g_bSpeechSoundActive != 0) || length > 80)
        address = SdlTownsImage32(SDL_TOWNS_MOUTH_PATTERNS);
    else if (length > 60)
        address = SdlTownsImage32(SDL_TOWNS_MOUTH_PATTERNS + 4);
    else if (length > 40)
        address = SdlTownsImage32(SDL_TOWNS_MOUTH_PATTERNS + 8);
    else if (length > 20)
        address = SdlTownsImage32(SDL_TOWNS_MOUTH_PATTERNS + 12);
    else if (length >= 5)
        address = SDL_TOWNS_MOUTH_SHORT;
    else
        address = SDL_TOWNS_MOUTH_SHORTEST;
    pattern = SdlTownsImageString(address);
    return pattern != 0 ? (char *)pattern : text;
}

/* WC2.EXP 0x72ce4: the name from its first capital letter, without the
 * spaces that end it, looked up as the release lists it. */
const char *SdlTownsName(const char *name)
{
    char listed[64];
    const char *start;
    const char *english;
    const char *japanese;
    size_t length;
    unsigned int entry;

    if (!SdlUsingTownsJapanese() || name == 0)
        return name;
    start = strpbrk(name, "ABCDEFGHIJKLMNOPQRSTUVWXYZ");
    SDL_strlcpy(listed, start != 0 ? start : name, sizeof(listed));
    length = strlen(listed);
    while (length > 0 && listed[length - 1] == ' ')
        listed[--length] = 0;
    for (entry = SDL_TOWNS_NAMES;
         entry < SDL_TOWNS_NAMES + SDL_TOWNS_NAME_COUNT * 8; entry += 8) {
        english = SdlTownsImageString(SdlTownsImage32(entry));
        if (english != 0 && strcmp(listed, english) == 0) {
            japanese = SdlTownsImageString(SdlTownsImage32(entry + 4));
            return japanese != 0 ? japanese : name;
        }
    }
    japanese = SdlTownsImageString(SdlTownsImage32(SDL_TOWNS_UNLISTED_NAME));
    return japanese != 0 ? japanese : name;
}

const char *SdlTranslateTownsText(const char *text)
{
    const char *english;
    const char *japanese;
    size_t index;

    if (!SdlUsingTownsJapanese() || text == 0)
        return text;
    for (index = 0; index < SDL_arraysize(g_aSdlTownsTexts); index++) {
        english = SdlTownsImageString(g_aSdlTownsTexts[index][0]);
        if (english != 0 && strcmp(text, english) == 0) {
            japanese = SdlTownsImageString(g_aSdlTownsTexts[index][1]);
            return japanese != 0 ? japanese : text;
        }
    }
    return text;
}

static unsigned int SdlTownsText32(const unsigned char *bytes)
{
    return bytes[0] | (unsigned int)bytes[1] << 8 |
        (unsigned int)bytes[2] << 16 | (unsigned int)bytes[3] << 24;
}

/* PILOTALK.J00 holds a packet for each speaker, itself a packet file of the
 * Japanese text of its messages, as COMMUNIC.Tnn holds the English. */
static int SdlLoadTownsRadioLine(int speaker, int message, char *text,
                                 size_t size)
{
    char name[] = "pilotalk.j00";
    unsigned char *packet;
    long packetSize;
    unsigned int count;
    unsigned int start;
    unsigned int end;
    size_t length;

    packetSize = GetNamedPacketSize(name, (short)speaker);
    if (packetSize < 8 || message < 0)
        return 0;
    packet = (unsigned char *)LoadPacketAllocated(name, (short)speaker);
    if (packet == 0)
        return 0;
    /* The table's words: the packet's size, then a word per message. */
    count = (SdlTownsText32(packet + 4) & 0xffffff) / 4;
    length = 0;
    if (count > 1 && (unsigned int)message < count - 1 &&
        count * 4 <= (unsigned long)packetSize) {
        start = SdlTownsText32(packet + 4 + message * 4) & 0xffffff;
        end = (unsigned int)message + 2 < count ?
            SdlTownsText32(packet + 8 + message * 4) & 0xffffff :
            SdlTownsText32(packet);
        if (start <= end && end <= (unsigned long)packetSize) {
            length = end - start;
            if (length >= size)
                length = size - 1;
            memcpy(text, packet + start, length);
        }
    }
    text[length] = 0;
    ReleasePacketHandle(packet);
    return text[0] != 0;
}

/* real_vid_transmit's text: the Japanese line when there is one, else the
 * packet the game names, read as the game reads it. */
long SdlLoadCommMessageText(char *packetFile, int speaker, short message,
                            char *text, size_t size)
{
    long packetSize;

    if (SdlUsingTownsJapanese() &&
        SdlLoadTownsRadioLine(speaker, message, text, size))
        return (long)strlen(text);
    packetSize = GetNamedPacketSize(packetFile, message);
    if (packetSize > 0)
        LoadPacketIntoBuffer(packetFile, message, text, 0);
    return packetSize;
}
