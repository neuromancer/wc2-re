/* The ships' thruster positions and the objects' exact screen scales, for the
 * enhanced renderer (video_state.c). */
#ifndef SDL_PORT_VIDEO_STATE_H
#define SDL_PORT_VIDEO_STATE_H

#ifdef __cplusplus
extern "C" {
#endif

void SdlSetThrusterScreenPosition(short object, float x, float y);
void SdlGetThrusterScreenPosition(short object, float *x, float *y);
void SdlSetObjectScreenScale(short object, short gameScale, double exactScale);
float SdlGetObjectScreenScale(short object, short gameScale);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_VIDEO_STATE_H */
