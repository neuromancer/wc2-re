/* Host events: the event pump, the mouse grab and spaceflight's frame rate
 * (events.c). */
#ifndef SDL_PORT_EVENTS_H
#define SDL_PORT_EVENTS_H

#include <SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

void SdlPumpEvents(void);
int SdlServiceAutopilotInput(int allowSkip);
int SdlAutopilotSequenceRunning(void);
/* Spaceflight's frame rate cap, which the game's speed follows, in half
 * frames a second: 40 (20 FPS) by default, 16 to 64 (8 to 32 FPS). It also
 * sets RunSpaceFlight's frame timer so that the cap alone sets the pace. */
void SdlSetFlightFrameRate(int halves);
/* Keeps the rate the player sets in flight with [ and ], in half frames a
 * second; the GUI launcher saves it with its settings. */
void SdlSetFlightFpsSaver(void (*saver)(int halves));
void SdlSetMouseGrab(int enabled);
void SdlSuspendMouseGrab(void);
void SdlResumeMouseGrab(void);
/* Mouse steering's centre, the reticle (issue #72). */
void SdlCentreFlightMouse(void);
void SdlFlightMouseOffset(short x, short y, short *dx, short *dy);
void SdlQueuePadKeyPress(SDL_Scancode key, Uint16 modifiers);
/* The afterburner, guns and throttle keys held in flight. */
void SdlSustainHeldFlightKeys(int controlHeld);
void SdlStartEventPump(void);
int SdlTranslateScanCode(SDL_Scancode scanCode);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_EVENTS_H */
