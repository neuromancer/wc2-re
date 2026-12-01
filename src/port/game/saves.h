/* The title menu's Continue save (saves.c); the port's HasSavedPilotCampaign
 * is declared with the game's functions. */
#ifndef SDL_PORT_SAVES_H
#define SDL_PORT_SAVES_H

#ifdef __cplusplus
extern "C" {
#endif

int SdlConfirmContinueOverwrite(void);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_SAVES_H */
