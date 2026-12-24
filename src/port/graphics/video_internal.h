#ifndef SDL_PORT_VIDEO_INTERNAL_H
#define SDL_PORT_VIDEO_INTERNAL_H

#include "sdl_port.h"

#define SDL_FRAME_WIDTH 320
#define SDL_FRAME_HEIGHT 200
#define SDL_DISPLAY_ASPECT_WIDTH 4
#define SDL_DISPLAY_ASPECT_HEIGHT 3

typedef enum SdlVideoBackend {
    SDL_VIDEO_BACKEND_INDEXED,
    SDL_VIDEO_BACKEND_GL_SHARP_BILINEAR
} SdlVideoBackend;

void SdlSetVideoBackend(SdlVideoBackend backend);
int SdlUsingGlRenderer(void);
void SdlSetEgaDitherEnabled(int enabled);
/* Hi-res HUD text in the enhanced renderer (wc1-re issue 29). */
void SdlSetHiResHudFonts(int enabled);
int SdlConfigureVideoWindow(Uint32 *windowFlags);
SDL_Rect SdlCalculateOutputViewport(int width, int height);
int SdlMapLogicalToWindow(SDL_Window *window, int logicalX, int logicalY,
                             int *windowX, int *windowY);
int SdlMapWindowToLogical(SDL_Window *window, int windowX, int windowY,
                             int *logicalX, int *logicalY);

int SdlGlRendererInitialize(SDL_Window *window);
void SdlGlRendererShutdown(void);
int SdlGlRendererPresent(const unsigned char *pixels,
                            const unsigned char *palette);
void SdlGlRendererWaitForVerticalBlank(void);
void SdlGlRendererBeginSpaceFrame(
    const struct ScreenViewportGeometry *geometry, int viewportMode,
    int fullViewportCopy, unsigned char clearColour);
void SdlGlRendererCompleteSpaceFrame(void);
void SdlGlRendererCancelSpaceFrame(void);
int SdlGlRendererRecordSpaceSprite(const struct Viewport *viewport, float x,
                                      float y, unsigned char *shape,
                                      short frame, short angle, float scale,
                                      short flip);

/* Hi-res HUD text (hires_hud.c): a layer at twice the frame's size, built on
 * each present and drawn by the GL renderer over the frame. */
#define SDL_HIRES_SCALE 2
#define SDL_HIRES_WIDTH (SDL_FRAME_WIDTH * SDL_HIRES_SCALE)
#define SDL_HIRES_HEIGHT (SDL_FRAME_HEIGHT * SDL_HIRES_SCALE)
void SdlBuildHiResHudLayer(const unsigned char *pixels);
const unsigned char *SdlTakeHiResHudLayer(int *changed);
/* Takes the game's letters that the layer redraws out of transparent text in
 * the frame given to the GPU, so that what is behind them shows there. */
void SdlEraseHiResGlyphInk(unsigned char *frame);
/* From the GL renderer: whether it can draw the layer, and the frame as the
 * game drew it without the mouse cursor. */
int SdlGlOverlayReady(void);
void SdlCopyFrameWithoutMouse(unsigned char *destination,
                              const unsigned char *pixels);

#endif
