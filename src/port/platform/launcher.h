/* The program's entry: the end of a --cutscene-only run, and the host's folder
 * picker for the game (launcher.c). */
#ifndef SDL_PORT_LAUNCHER_H
#define SDL_PORT_LAUNCHER_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void SdlFinishCutsceneOnly(void);
/* The host's folder picker, opened in start: 1 with the chosen folder in
 * path, 0 when the player cancels, -1 when this build has none or it fails. */
int SdlPickFolder(const char *start, char *path, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_LAUNCHER_H */
