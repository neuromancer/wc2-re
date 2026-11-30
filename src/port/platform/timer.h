/* The title sequence's frame pacing (timer.c). The Win32 timers that timer.c
 * stands in for are declared in win32.h. */
#ifndef SDL_PORT_TIMER_H
#define SDL_PORT_TIMER_H

#ifdef __cplusplus
extern "C" {
#endif

void SdlPaceTitleFrame(int ticks);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_TIMER_H */
