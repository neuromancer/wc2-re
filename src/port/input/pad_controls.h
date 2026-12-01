/* The Custom joystick mode in play (pad_controls.c). */
#ifndef SDL_PORT_PAD_CONTROLS_H
#define SDL_PORT_PAD_CONTROLS_H

#include <SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Custom buttons, hats and axes, serialized as control=function lines. */
void SdlSetPadBindings(const char *bindings);
const Uint8 *SdlPadKeyboardState(const Uint8 *keys);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_PAD_CONTROLS_H */
