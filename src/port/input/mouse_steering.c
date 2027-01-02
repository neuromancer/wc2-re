/* Smooth mouse steering, a launcher option: the pointer's distance from the
 * reticle follows a curve up to the edge of the view, and a turn between two
 * whole rates alternates between them from frame to frame. */
#include "game.h"

#include <stdlib.h>

/* Turn levels run to 8, in fixed point. */
#define SDL_STEERING_ONE 256
#define SDL_STEERING_FULL (8 * SDL_STEERING_ONE)
/* Full rate comes this far inside the view's edge, where the pointer stops. */
#define SDL_STEERING_EDGE 2

/* The distance from the reticle at which each curve point lies; the first ends
 * the dead zone and the last gives the full rate. */
static const short g_asSdlYawCurve[8] = {8, 38, 55, 68, 80, 91, 101, 110};
static const short g_asSdlPitchCurve[8] = {5, 20, 27, 34, 39, 45, 50, 55};

static int g_bSdlSmoothMouse;
/* By g_anFlightInput's axes: 0 is pitch, 1 is yaw. */
static int g_anSdlMouseLevel[2];
static int g_anSdlTurnRemainder[2];

void SdlSetSmoothMouseSteering(int enabled)
{
    g_bSdlSmoothMouse = enabled;
    SdlResetSmoothMouseSteering();
}

void SdlResetSmoothMouseSteering(void)
{
    g_anSdlMouseLevel[0] = g_anSdlMouseLevel[1] = 0;
    g_anSdlTurnRemainder[0] = g_anSdlTurnRemainder[1] = 0;
}

/* The level, -SDL_STEERING_FULL to SDL_STEERING_FULL, for a pointer offset
 * with room for it to travel that way. */
static int SdlSteeringLevel(int offset, int room, const short *curve)
{
    int distance = abs(offset);
    int level;
    int i;

    /* A cockpit with less room than the curve needs gets a steeper one. */
    room -= SDL_STEERING_EDGE;
    if (room > 0 && room < curve[7])
        distance = distance * curve[7] / room;
    if (distance < curve[0])
        return 0;
    if (distance >= curve[7]) {
        level = SDL_STEERING_FULL;
    } else {
        for (i = 6; distance < curve[i]; i--)
            ;
        level = (i * SDL_STEERING_FULL +
                 (distance - curve[i]) * SDL_STEERING_FULL / (curve[i + 1] - curve[i])) / 7;
    }
    return offset < 0 ? -level : level;
}

void SdlSmoothMouseLevels(short x, short y, int rolling, short *yaw, short *pitch)
{
    int dx = x - g_15_nStoredScreenViewCentreX;
    int dy = y - g_37_nViewCenterY;
    int yawLevel;
    int pitchLevel;

    if (!g_bSdlSmoothMouse)
        return;
    yawLevel = SdlSteeringLevel(
        dx, dx < 0 ? g_15_nStoredScreenViewCentreX - g_27_stViewScratchInfo.left
                   : g_27_stViewScratchInfo.right - g_15_nStoredScreenViewCentreX,
        g_asSdlYawCurve);
    pitchLevel = SdlSteeringLevel(
        dy, dy < 0 ? g_37_nViewCenterY - g_27_stViewScratchInfo.top
                   : g_27_stViewScratchInfo.bottom - g_37_nViewCenterY,
        g_asSdlPitchCurve);
    *yaw = (short)(yawLevel / SDL_STEERING_ONE);
    *pitch = (short)(pitchLevel / SDL_STEERING_ONE);
    if (!rolling) {
        g_anSdlMouseLevel[0] = pitchLevel;
        g_anSdlMouseLevel[1] = yawLevel;
    }
}

/* This frame's whole degrees of a turn, carrying the fraction to the next. */
static short SdlSteeringTurn(int axis, int rate)
{
    int turn;

    if (g_anSdlMouseLevel[axis] == 0) {
        g_anSdlTurnRemainder[axis] = 0;
        return 0;
    }
    g_anSdlTurnRemainder[axis] += rate * g_anSdlMouseLevel[axis] / 8;
    turn = g_anSdlTurnRemainder[axis] / SDL_STEERING_ONE;
    g_anSdlTurnRemainder[axis] -= turn * SDL_STEERING_ONE;
    return (short)turn;
}

/* Whether an axis still holds what the pointer set, not a key or a stick. */
static int SdlMouseHoldsAxis(int axis)
{
    return g_nCockpitControlState != 0 &&
           g_anFlightInput[axis] == g_anSdlMouseLevel[axis] / SDL_STEERING_ONE;
}

void SdlSmoothMouseRotation(void)
{
    const ObjectTypeData *type = &g_aObjectTypeData[g_acObjectType[0]];

    if (!g_bSdlSmoothMouse)
        return;
    /* As players_flight_dynamics: yawRate turns pitch, and pitchRate yaw. */
    if (SdlMouseHoldsAxis(0))
        g_anObjectPitchRotation[0] = SdlSteeringTurn(0, type->yawRate);
    if (SdlMouseHoldsAxis(1))
        g_anObjectYawRotation[0] = (short)-SdlSteeringTurn(1, type->pitchRate);
}
