/* FM Towns data and its sound format (fmtowns.c). */
#ifndef SDL_PORT_FMTOWNS_H
#define SDL_PORT_FMTOWNS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A sample in the Towns sound format: its 8-bit sign-magnitude samples,
 * their count and rate, and its loop (loopEnd 0 for none). */
typedef struct SdlTownsSample {
    const unsigned char *samples;
    unsigned int count;
    unsigned int rate;
    unsigned int loopStart;
    unsigned int loopEnd;
} SdlTownsSample;

int SdlUsingTownsData(void);
/* Japanese plays the Towns release's Japanese data; it needs Towns data. */
int SdlSetTownsJapanese(int japanese);
int SdlUsingTownsJapanese(void);
/* A bare file name, or its Japanese counterpart (SdlCampaignPath). */
const char *SdlTownsFilename(const char *path);
/* WC2.EXP's data, by its address once loaded, while Japanese plays; 0 for an
 * address outside it. */
unsigned int SdlTownsImage32(unsigned int address);
const char *SdlTownsImageString(unsigned int address);
int SdlParseTownsSample(const unsigned char *data, size_t size,
                        SdlTownsSample *sample);
/* A voice for PlayRawSpeechBuffer, in the other releases' form. */
void SdlReadTownsVoice(void **buffer, size_t *size, int *rate);
/* SendCommMenuChoice's line of the player's, freed with ReleasePacketHandle. */
void *SdlLoadPlayerCommLine(short line);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_FMTOWNS_H */
