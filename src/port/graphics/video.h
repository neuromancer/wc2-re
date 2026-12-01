/* Frame presentation (video.c). */
#ifndef SDL_PORT_VIDEO_H
#define SDL_PORT_VIDEO_H

#include <SDL.h>

struct ScreenViewportGeometry;
struct Viewport;

#ifdef __cplusplus
extern "C" {
#endif

void SdlDrawViewportStatic(struct Viewport *viewport, int effect,
                           unsigned short colour);
int SdlCanDrawMenuCursor(void);
void SdlShowFrameRateText(const char *text);
int SdlInitializeVideo(SDL_Window *window);
int SdlPresentIndexedFrame(const unsigned char *pixels,
                           const unsigned char *palette);
void SdlBeginSpaceFrame(
    const struct ScreenViewportGeometry *geometry, int viewportMode,
    int fullViewportCopy, unsigned char clearColour);
void SdlCompleteSpaceFrame(void);
void SdlCancelSpaceFrame(void);
int SdlRecordSpaceSprite(
    const struct Viewport *viewport, float x, float y,
    unsigned char *shape, short frame, short angle, float scale,
    short flip);
void SdlShutdownVideo(void);
void SdlWaitForVerticalBlank(void);
void SdlRedrawFrame(void);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_VIDEO_H */
