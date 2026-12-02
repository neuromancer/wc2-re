/* FM Towns data: WC2.EXP beside GAMEDAT. Its voices and effects are samples
 * in the Towns sound format, read from the user's files as they load, as
 * wc1-re reads WC1's. */
#include "game.h"

#include "game/fmtowns.h"

#include <ctype.h>
#include <string.h>

/* Name, number, sample count, loop start and length, rate and base note. */
#define SDL_TOWNS_SAMPLE_HEADER 32
/* The revision whose addresses the port reads: "FM-Towns Version F2.1". */
#define SDL_TOWNS_VERSION 0x4a49c
/* A line of the Towns COMMUNIC.YOU. */
#define SDL_TOWNS_PLAYER_LINE 20

static int g_nSdlTownsData = -1;
static int g_bSdlTownsJapanese;
static unsigned char *g_pSdlTownsImage;
static size_t g_nSdlTownsImageSize;
/* CAMPAIGN.J00-J02 and COMMUNIC.J00-J99, named once for every thread. */
static char g_aszSdlTownsCampaigns[3][13];
static char g_aszSdlTownsVoices[100][13];

static unsigned int SdlTowns32(const unsigned char *bytes)
{
    return bytes[0] | (unsigned int)bytes[1] << 8 |
        (unsigned int)bytes[2] << 16 | (unsigned int)bytes[3] << 24;
}

/* The Towns executable stands beside GAMEDAT, which RunGameApplication
 * enters as the game starts. */
static const char *SdlTownsExecutable(void)
{
    char current[4096];
    const char *leaf;

    if (GetCurrentDirectoryA(sizeof(current), current) == 0)
        return "WC2.EXP";
    leaf = current + strlen(current);
    while (leaf > current && leaf[-1] != '/' && leaf[-1] != '\\')
        leaf--;
    return SDL_strcasecmp(leaf, "gamedat") == 0 ? "../WC2.EXP" : "WC2.EXP";
}

/* The Towns executable is a Phar Lap P3 program. */
int SdlUsingTownsData(void)
{
    char header[2];
    int file;
    int bytesRead;

    if (g_nSdlTownsData >= 0)
        return g_nSdlTownsData;
    file = _open(SdlTownsExecutable(), 0x8000);
    if (file == -1)
        return 0;
    bytesRead = (int)_read(file, header, sizeof(header));
    _close(file);
    g_nSdlTownsData = bytesRead == (int)sizeof(header) &&
        memcmp(header, "P3", sizeof(header)) == 0;
    return g_nSdlTownsData;
}

/* WC2.EXP's load image is packed in Phar Lap P3 runs: a 16-bit count, then
 * as many bytes, or, with bit 15 set, a pattern's length and the pattern,
 * repeated to fill count & 0x7fff bytes (zeros for an empty pattern). Once
 * unpacked, its addresses are offsets into it. */
static int SdlLoadTownsImage(void)
{
    static const char version[] = "FM-Towns Version F2.1";
    char path[4096];
    unsigned char *file;
    unsigned char *image;
    size_t fileSize;
    size_t position;
    size_t end;
    size_t used;
    unsigned int memory;

    if (g_pSdlTownsImage != 0)
        return 1;
    if (!SdlResolvePath(SdlTownsExecutable(), path, sizeof(path)))
        return 0;
    file = (unsigned char *)SDL_LoadFile(path, &fileSize);
    if (file == 0)
        return 0;
    image = 0;
    used = 0;
    if (fileSize < 0x80 || memcmp(file, "P3", 2) != 0 || (file[0x72] & 1) == 0)
        goto invalid;
    position = SdlTowns32(file + 0x26);
    end = position + SdlTowns32(file + 0x2a);
    memory = SdlTowns32(file + 0x74);
    if (end > fileSize || end < position || memory > 4 * 1024 * 1024 ||
        (image = (unsigned char *)SDL_calloc(memory, 1)) == 0)
        goto invalid;
    while (position + 2 <= end) {
        unsigned int count = file[position] | file[position + 1] << 8;
        unsigned int length;
        unsigned int index;

        position += 2;
        if ((count & 0x8000) == 0) {
            if (count > end - position || count > memory - used)
                goto invalid;
            memcpy(image + used, file + position, count);
            position += count;
            used += count;
            continue;
        }
        count &= 0x7fff;
        if (position >= end || count > memory - used)
            goto invalid;
        length = file[position++];
        if (length > end - position)
            goto invalid;
        for (index = 0; index < count && length != 0; index++)
            image[used + index] = file[position + index % length];
        position += length;
        used += count;
    }
    if (used != memory || SDL_TOWNS_VERSION + sizeof(version) > memory ||
        memcmp(image + SDL_TOWNS_VERSION, version, sizeof(version)) != 0)
        goto invalid;
    SDL_free(file);
    g_pSdlTownsImage = image;
    g_nSdlTownsImageSize = memory;
    return 1;

invalid:
    SDL_free(image);
    SDL_free(file);
    return 0;
}

unsigned int SdlTownsImage32(unsigned int address)
{
    if (g_pSdlTownsImage == 0 || address > g_nSdlTownsImageSize - 4)
        return 0;
    return SdlTowns32(g_pSdlTownsImage + address);
}

const char *SdlTownsImageString(unsigned int address)
{
    if (g_pSdlTownsImage == 0 || address >= g_nSdlTownsImageSize ||
        memchr(g_pSdlTownsImage + address, 0, g_nSdlTownsImageSize - address) == 0)
        return 0;
    return (const char *)g_pSdlTownsImage + address;
}

int SdlSetTownsJapanese(int japanese)
{
    int index;

    if (japanese && !SdlUsingTownsData()) {
        SDL_SetError("Japanese needs the FM Towns WC2.EXP and GAMEDAT");
        return 0;
    }
    if (japanese && !SdlLoadTownsImage()) {
        SDL_SetError("Japanese needs the FM Towns WC2.EXP F2.1");
        return 0;
    }
    for (index = 0; index < 3; index++)
        SDL_snprintf(g_aszSdlTownsCampaigns[index], 13, "campaign.j%02d", index);
    for (index = 0; index < 100; index++)
        SDL_snprintf(g_aszSdlTownsVoices[index], 13, "communic.j%02d", index);
    g_bSdlTownsJapanese = japanese != 0;
    return 1;
}

int SdlUsingTownsJapanese(void)
{
    return g_bSdlTownsJapanese;
}

/* The Towns release keeps its Japanese data beside the English: WC2.EXP
 * opens CAMPAIGN.J0n for CAMPAIGN.S0n, whose files name the rest, and
 * COMMUNIC.Jnn for COMMUNIC.Snn, the radio's voices. */
const char *SdlTownsFilename(const char *path)
{
    if (!g_bSdlTownsJapanese || path == 0 || strlen(path) != 12)
        return path;
    if (SDL_strncasecmp(path, "campaign.s0", 11) == 0 &&
        path[11] >= '0' && path[11] <= '2')
        return g_aszSdlTownsCampaigns[path[11] - '0'];
    if (SDL_strncasecmp(path, "communic.s", 10) == 0 &&
        isdigit((unsigned char)path[10]) && isdigit((unsigned char)path[11]))
        return g_aszSdlTownsVoices[(path[10] - '0') * 10 + path[11] - '0'];
    return path;
}

int SdlParseTownsSample(const unsigned char *data, size_t size,
                        SdlTownsSample *sample)
{
    unsigned int count;
    unsigned int loopStart;
    unsigned int loopLength;
    unsigned int rate;

    if (size < SDL_TOWNS_SAMPLE_HEADER || size > 4 * 1024 * 1024)
        return 0;
    count = SdlTowns32(data + 12);
    loopStart = SdlTowns32(data + 16);
    loopLength = SdlTowns32(data + 20);
    /* 98 rate units a kilohertz: 0x0620 is 16 kHz. */
    rate = (data[24] | data[25] << 8) * 1000U / 98;
    /* Several shipped effects overstate their payload by two bytes. */
    if (count == 0 || count > size - SDL_TOWNS_SAMPLE_HEADER + 2 ||
        rate < 1000 || rate > 48000 || data[26] != 0 || data[27] != 0 ||
        data[28] != 60)
        return 0;
    if (count > size - SDL_TOWNS_SAMPLE_HEADER)
        count = (unsigned int)(size - SDL_TOWNS_SAMPLE_HEADER);
    if (count == 0 || loopStart > count + 2 ||
        loopLength > count + 2 - loopStart)
        return 0;
    sample->samples = data + SDL_TOWNS_SAMPLE_HEADER;
    sample->count = count;
    sample->rate = rate;
    sample->loopStart = loopStart < count ? loopStart : count;
    sample->loopEnd = loopLength == 0 ? 0
        : loopStart + loopLength < count ? loopStart + loopLength : count;
    return 1;
}

/* A Towns voice is a sample in the Towns format, whose bit 7 marks a
 * positive value. Its samples become the unsigned bytes around 0x80 of the
 * other releases' voices, at the rate its header gives. */
void SdlReadTownsVoice(void **buffer, size_t *size, int *rate)
{
    SdlTownsSample sample;
    unsigned char *bytes;
    unsigned int index;

    if (!SdlUsingTownsData() ||
        !SdlParseTownsSample((const unsigned char *)*buffer, *size, &sample))
        return;
    bytes = (unsigned char *)*buffer + SDL_TOWNS_SAMPLE_HEADER;
    for (index = 0; index < sample.count; index++) {
        if ((bytes[index] & 0x80) == 0)
            bytes[index] = (unsigned char)(0x80 - bytes[index]);
    }
    *buffer = bytes;
    *size = sample.count;
    *rate = (int)sample.rate;
}

/* The Towns COMMUNIC.YOU, which its INSULT.EXP edits, holds the player's
 * lines in 20-byte slots, not packets; the expansions' YU2 and YU3 too. A
 * line takes memory as LoadPacketAllocated's would. */
void *SdlLoadPlayerCommLine(short line)
{
    char name[] = "communic.you";
    char slot[SDL_TOWNS_PLAYER_LINE + 1];
    char *text;
    int file;
    int bytesRead;

    if (!SdlUsingTownsData())
        return LoadPacketAllocated(name, line);
    memset(slot, 0, sizeof(slot));
    file = _open(name, 0x8000);
    if (file != -1) {
        if (line >= 0 &&
            _lseek(file, (long)line * SDL_TOWNS_PLAYER_LINE, SEEK_SET) >= 0) {
            bytesRead = (int)_read(file, slot, SDL_TOWNS_PLAYER_LINE);
            if (bytesRead < 0)
                slot[0] = 0;
        }
        _close(file);
    }
    text = (char *)AllocateTaggedMemory(sizeof(slot), 0x40);
    if (text != 0)
        memcpy(text, slot, sizeof(slot));
    return text;
}
