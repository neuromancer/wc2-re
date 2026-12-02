/* A campaign's cutscene played alone, for --cutscene-only, and which line a
 * cutscene's voice belongs to (cutscene.c). */
#ifndef SDL_PORT_CUTSCENE_H
#define SDL_PORT_CUTSCENE_H

#ifdef __cplusplus
extern "C" {
#endif

extern int g_bSdlCutsceneOnly;
void SdlRunSelectedCampaignCutscene(void);

/* Opcode 0x8a begins a line, and PlayRawSpeechBuffer starts a voice; the
 * voice's end ends the line only if no other line has begun since. */
void SdlStartCutsceneLine(void);
void SdlStartCutsceneVoice(void);
int SdlCutsceneVoiceEndsLine(void);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_CUTSCENE_H */
