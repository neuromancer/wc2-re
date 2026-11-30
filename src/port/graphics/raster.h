/* What the raster library's portable counterparts add to the original's
 * routines (raster.c). */
#ifndef SDL_PORT_RASTER_H
#define SDL_PORT_RASTER_H

struct Viewport;

#ifdef __cplusplus
extern "C" {
#endif

int SdlClipViewportCopy(struct Viewport *source, struct Viewport *destination);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_RASTER_H */
