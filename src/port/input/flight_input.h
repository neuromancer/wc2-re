/* The keyboard and mouse in flight: keys that act while held and mouse
 * steering's centre (flight_input.c). */
#ifndef SDL_PORT_FLIGHT_INPUT_H
#define SDL_PORT_FLIGHT_INPUT_H

#ifdef __cplusplus
extern "C" {
#endif

/* events.c, when a game key goes down. */
void SdlNoteGameKeyPress(int scanCode);
/* The afterburner, guns and throttle keys held in flight. */
void SdlSustainHeldFlightKeys(int controlHeld);
/* Mouse steering's centre, the reticle (issue #72). */
void SdlCentreFlightMouse(void);
void SdlFlightMouseOffset(short x, short y, short *dx, short *dy);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_FLIGHT_INPUT_H */
