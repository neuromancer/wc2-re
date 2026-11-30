/* Smooth spaceflight's in-between frames (interpolation.c). */
#ifndef SDL_PORT_INTERPOLATION_H
#define SDL_PORT_INTERPOLATION_H

#include "platform/win32.h"

#ifdef __cplusplus
extern "C" {
#endif

void SdlSetFrameInterpolation(int enabled);
void SdlResetFrameInterpolation(void);
void SdlCaptureFlightPoses(void);
void SdlSnapshotFlightChildren(int drawObjects);
void SdlCaptureFlightView(void);
void SdlDeferFlightFrame(int flightLoop);
int SdlFlightFrameDeferred(void);
int SdlDrawingInterpolatedFrame(void);
int SdlKeepStepShipView(short obj);
void SdlDrawInterpolatedFlightFrame(int alpha);
void SdlPresentInterpolatedFlightFrames(DWORD deadline, long interval);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_INTERPOLATION_H */
