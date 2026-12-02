/* FM Towns Japanese text (towns_text.c). */
#ifndef SDL_PORT_TOWNS_TEXT_H
#define SDL_PORT_TOWNS_TEXT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Whether Japanese is playing and the text holds Shift-JIS. */
int SdlTownsJapaneseText(const char *text);
/* The width of Japanese text, or -1 to measure it as the game does. */
int SdlMeasureTownsText(const char *text);
/* Draw Japanese text in the current text context from origin, wrapping at
 * the viewport's edge; 0 leaves other text to the game. */
int SdlDrawTownsText(const char *text, int origin);
/* One byte of Japanese text the game draws a character at a time. */
int SdlDrawTownsCharacter(unsigned char character);
/* For SdlExpandCutsceneText: how many bytes of Japanese text start at source,
 * kept whole, or a placeholder ($N, $C, $K, $L, $F), whose byte in the other
 * releases' text then sets token. */
int SdlTownsTextSpan(const unsigned char *source, unsigned char *token);
/* The text AnimateCutsceneSpeakerMouth reads a line's mouth from: in
 * Japanese, WC2.EXP's pattern of Latin letters instead. */
char *SdlCutsceneMouthText(char *text);
/* In Japanese, a radio speaker's name as WC2.EXP gives it; else the name. */
const char *SdlTownsName(const char *name);
/* In Japanese, the Japanese for one of the game's English texts that the
 * Towns release translates; else the text. */
const char *SdlTranslateTownsText(const char *text);
/* real_vid_transmit's text for a speaker's message, from the packet it names
 * or, in Japanese, PILOTALK.J00; the size of the text, 0 for none. */
long SdlLoadCommMessageText(char *packetFile, int speaker, short message,
                            char *text, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_TOWNS_TEXT_H */
