#include "video_internal.h"
#include "sdl2-re/viewport.h"
#include "game_data.h"

static SdlVideoBackend g_videoBackend;
static float g_afThrusterScreenX[SPACE_OBJECT_COUNT];
static float g_afThrusterScreenY[SPACE_OBJECT_COUNT];

void SdlSetThrusterScreenPosition(short object, float x, float y)
{
    g_afThrusterScreenX[object] = x;
    g_afThrusterScreenY[object] = y;
}

void SdlGetThrusterScreenPosition(short object, float *x, float *y)
{
    *x = g_afThrusterScreenX[object];
    *y = g_afThrusterScreenY[object];
}

/* Each object's unrounded screen scale for the enhanced layer, with the 8.8
 * scale the game stored at the same time. */
static float g_afExactScreenScale[SPACE_OBJECT_COUNT];
static short g_asExactScreenScaleBase[SPACE_OBJECT_COUNT];

void SdlSetObjectScreenScale(short object, short gameScale, double exactScale)
{
    if (object < 0 || object >= SPACE_OBJECT_COUNT)
        return;
    g_afExactScreenScale[object] = (float)exactScale;
    g_asExactScreenScaleBase[object] = gameScale;
}

/* The unrounded scale while the game's own is still the one stored with it;
 * a scale the game set some other way is used as it is. */
float SdlGetObjectScreenScale(short object, short gameScale)
{
    if (object >= 0 && object < SPACE_OBJECT_COUNT &&
        g_asExactScreenScaleBase[object] == gameScale &&
        g_afExactScreenScale[object] > 0.0f)
        return g_afExactScreenScale[object];
    return (float)gameScale;
}

void SdlSetVideoBackend(SdlVideoBackend backend)
{
    if (backend == SDL_VIDEO_BACKEND_GL_SHARP_BILINEAR)
        g_videoBackend = backend;
    else
        g_videoBackend = SDL_VIDEO_BACKEND_INDEXED;
}

int SdlUsingGlRenderer(void)
{
    return g_videoBackend == SDL_VIDEO_BACKEND_GL_SHARP_BILINEAR;
}

int SdlConfigureVideoWindow(Uint32 *windowFlags)
{
    if (windowFlags == 0)
        return 0;
    if (!SdlUsingGlRenderer())
        return 1;
#ifdef __EMSCRIPTEN__
    /* WebGL 2. */
    if (SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) != 0 ||
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0) != 0 ||
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                            SDL_GL_CONTEXT_PROFILE_ES) != 0 ||
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1) != 0)
        return 0;
#else
    if (SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) != 0 ||
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2) != 0 ||
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                            SDL_GL_CONTEXT_PROFILE_CORE) != 0 ||
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1) != 0)
        return 0;
#endif
#ifdef __APPLE__
    if (SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS,
                            SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG) != 0)
        return 0;
#endif
    *windowFlags |= SDL_WINDOW_OPENGL;
    return 1;
}

/* Mode 13h artwork is composed for a 4:3 display. */
static const SdlDisplayGeometry g_display = {
    SDL_FRAME_WIDTH, SDL_FRAME_HEIGHT, SDL_DISPLAY_ASPECT_WIDTH, SDL_DISPLAY_ASPECT_HEIGHT
};

SDL_Rect SdlCalculateOutputViewport(int width, int height)
{
    return SdlFitViewport(width, height, g_display.aspectWidth, g_display.aspectHeight);
}

int SdlMapLogicalToWindow(SDL_Window *window, int logicalX, int logicalY, int *windowX, int *windowY)
{
    return SdlLogicalToWindow(&g_display, window, logicalX, logicalY, windowX, windowY);
}

int SdlMapWindowToLogical(SDL_Window *window, int windowX, int windowY, int *logicalX, int *logicalY)
{
    return SdlWindowToLogical(&g_display, window, windowX, windowY, logicalX, logicalY);
}
