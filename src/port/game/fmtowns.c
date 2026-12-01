/* FM Towns data: WC2.EXP beside GAMEDAT. Its voices and effects are samples
 * in the Towns sound format, read from the user's files as they load, as
 * wc1-re reads WC1's. */
#include "game.h"

#include "game/fmtowns.h"

#include <ctype.h>
#include <string.h>

/* Name, number, sample count, loop start and length, rate and base note. */
#define SDL_TOWNS_SAMPLE_HEADER 32
/* A line of the Towns COMMUNIC.YOU. */
#define SDL_TOWNS_PLAYER_LINE 20

static int g_nSdlTownsData = -1;
static int g_bSdlTownsJapanese;
/* CAMPAIGN.J00-J02 and COMMUNIC.J00-J99, named once for every thread. */
static char g_aszSdlTownsCampaigns[3][13];
static char g_aszSdlTownsVoices[100][13];

static unsigned int SdlTowns32(const unsigned char *bytes)
{
    return bytes[0] | (unsigned int)bytes[1] << 8 |
        (unsigned int)bytes[2] << 16 | (unsigned int)bytes[3] << 24;
}

/* The Towns executable, a Phar Lap P3 program, stands beside GAMEDAT. */
int SdlUsingTownsData(void)
{
    char header[2];
    int file;
    int bytesRead;

    if (g_nSdlTownsData >= 0)
        return g_nSdlTownsData;
    file = _open("WC2.EXP", 0x8000);
    if (file == -1)
        return 0;
    bytesRead = (int)_read(file, header, sizeof(header));
    _close(file);
    g_nSdlTownsData = bytesRead == (int)sizeof(header) &&
        memcmp(header, "P3", sizeof(header)) == 0;
    return g_nSdlTownsData;
}

int SdlSetTownsJapanese(int japanese)
{
    int index;

    if (japanese && !SdlUsingTownsData()) {
        SDL_SetError("Japanese needs the FM Towns WC2.EXP and GAMEDAT");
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
