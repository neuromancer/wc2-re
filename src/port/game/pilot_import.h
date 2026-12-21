/* Pilots from other games: an expansion takes a WC2 or SO1 pilot, and the
 * personnel database's [T]ransfer takes WC1's (pilot_import.c). */
#ifndef SDL_PORT_PILOT_IMPORT_H
#define SDL_PORT_PILOT_IMPORT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

int SdlTryImportExpansionPilot(void);
/* WC1's saved games for the personnel database's transfer (issue #71). */
char *SdlLegacyGameDataPath(int dosVersion);
int SdlFindLegacyGameData(int dosVersion, const char *preferences,
                          const char *install, char *result, size_t size);
/* The DOS version's WC1 folder, found or picked (issue #78): 1 with it in
 * result, 0 when the player cancels, -1 to type its path. */
int SdlLocateDosLegacyGameData(char *result, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_PILOT_IMPORT_H */
