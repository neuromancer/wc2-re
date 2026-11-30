/* Keyboard sampling for the game's input (input.c). The Win32 stand-ins that
 * input.c defines are declared in platform/win32.h. */
#ifndef SDL_PORT_INPUT_H
#define SDL_PORT_INPUT_H

#include <SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

void SdlSetKeyboardSnapshot(const Uint8 *keys);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_INPUT_H */
