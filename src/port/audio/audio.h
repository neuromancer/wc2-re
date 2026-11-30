/* Audio output: the SDL device that runs the game's mixer (audio.c). */
#ifndef SDL_PORT_AUDIO_H
#define SDL_PORT_AUDIO_H

#include "platform/win32.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*SdlAudioMixer)(void *, unsigned int);
int SdlStartAudio(SdlAudioMixer mixer,
                  CRITICAL_SECTION *criticalSection,
                  unsigned int *tick);
void SdlStopAudio(void);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_AUDIO_H */
