/* A campaign's cutscene played alone, for --cutscene-only (cutscene.c). */
#ifndef SDL_PORT_CUTSCENE_H
#define SDL_PORT_CUTSCENE_H

#ifdef __cplusplus
extern "C" {
#endif

extern int g_bSdlCutsceneOnly;
void SdlRunSelectedCampaignCutscene(void);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_CUTSCENE_H */
