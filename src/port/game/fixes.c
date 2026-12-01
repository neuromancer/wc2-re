/* Fixes of the original's own bugs, shared by WC2 and both expansions in
 * their DOS and Kilrathi Saga releases (issue #9 and others). */
#include "game.h"

/* A cloaked ship decloaks only when it fires, so one that never fires stays
 * hidden all mission (issue #9): after a minute it decloaks as firing would,
 * then waits half a minute before cloaking again. */
#define SDL_CLOAK_LIMIT_FRAMES 1200
#define SDL_CLOAK_RECHARGE_FRAMES 600

static short g_asSdlCloakRecharge[10];

/* house_keep_objects, each frame, for the AI's ships 1-9. */
void SdlLimitShipCloak(short ship)
{
    if (g_asSdlCloakRecharge[ship] > 0)
        g_asSdlCloakRecharge[ship]--;
    if (g_anShipCloakState[ship] == 1 &&
        g_asShipCloakElapsedFrames[ship] >= SDL_CLOAK_LIMIT_FRAMES) {
        ResetShipCloakState(ship);
        g_asSdlCloakRecharge[ship] = SDL_CLOAK_RECHARGE_FRAMES;
    }
}

int SdlShipCloakRecharged(short ship)
{
    return ship < 0 || ship >= (short)SDL_arraysize(g_asSdlCloakRecharge) ||
           g_asSdlCloakRecharge[ship] == 0;
}

/* Set_up_ship_info, for a new ship in the slot. */
void SdlResetShipCloakRecharge(short ship)
{
    if (ship >= 0 && ship < (short)SDL_arraysize(g_asSdlCloakRecharge))
        g_asSdlCloakRecharge[ship] = 0;
}

/* Passing within 1500 m of a nav-point objective marks it visited, which lost
 * the way home on a path that returns to the same nav point (issue #9): such a
 * later objective, with another nav point between it and the earlier one, is
 * not visited by passing it. */
int SdlObjectiveIsPendingReturn(short objective)
{
    short nav;
    int index;
    int earlier;
    int elsewhere;

    if (g_aMissionObjectives[objective].type != 0 ||
        hidden_objective(objective) != 0)
        return 0;
    nav = g_aMissionObjectives[objective].index;
    for (index = g_cCurrentNavPointIndex + 1;
         index < g_cMissionObjectiveCount && g_abFlightPath[index] != -1; index++) {
        if (g_abFlightPath[index] != objective)
            continue;
        elsewhere = 0;
        for (earlier = index - 1; earlier >= 0; earlier--) {
            short other = g_abFlightPath[earlier];

            if (g_aMissionObjectives[other].type != 0 || hidden_objective(other) != 0)
                continue;
            if (g_aMissionObjectives[other].index != nav)
                elsewhere = 1;
            else if (elsewhere)
                return 1;
        }
    }
    return 0;
}

/* A queued mid-flight scene plays when a sphere is cleared of Kilrathi: only
 * in the sphere that queued it (issue #9). It stays queued until then, for the
 * missions that end the flight with scene 117. */
static short g_nSdlQueuedSceneNavPoint = -1;

/* ProcessMissionWaveCommands, for each scene command. Modes 0-3 and 5 queue
 * the scene; 4 plays it at once and leaves any scene queued before alone. */
void SdlNoteQueuedSceneNavPoint(int mode)
{
    if (mode >= 0 && mode <= 5 && mode != 4)
        g_nSdlQueuedSceneNavPoint = g_nCurrentNavPoint;
}

/* ProcessEnemyWaveCompletion, before arming the queued scene. */
int SdlQueuedSceneIsHere(void)
{
    return g_nSdlQueuedSceneNavPoint == -1 ||
           g_nSdlQueuedSceneNavPoint == g_nCurrentNavPoint;
}

/* coming_home, for a fighter at home. Landing at home ends a routed ship too;
 * see cruise_home. */
void SdlLandShipAtHome(short obj)
{
    if (g_asShipMissionType[obj] == MISSION_TYPE_ROUT &&
        g_asShipMissionIndex[obj] >= 0 &&
        g_asShipMissionIndex[obj] < MISSION_SHIP_COUNT)
        g_aMissionShips[g_asShipMissionIndex[obj]].state = 3;
    remove_object(obj);
}

/* coming_home, when home is not in this sphere: the ship has reached where
 * home would be. A fighter lands; a capital ship stops. */
void SdlReachAbsentHome(short obj)
{
    if (g_aeObjectClass[obj] == OBJECT_CLASS_SHIP)
        SdlLandShipAtHome(obj);
    else
        approach_zero_speed(obj);
}

/* TryBeginStarSystemJump: a jump needs an active nav point in another system,
 * or CompleteStarSystemJump reads past the nav points. */
int SdlStarSystemJumpHasDestination(void)
{
    short nav;

    for (nav = 0; nav < MISSION_NAV_POINT_COUNT; nav++) {
        if (g_aMissionNavPoints[nav].type != 0 &&
            g_aMissionNavPoints[nav].systemIndex != g_nCurStellarSystem &&
            g_aMissionNavPoints[nav].field_2e != 0)
            return 1;
    }
    return 0;
}

/* regulate_turn. The player's ship cannot steer during its jump, so avoiding a
 * collision only held the jump up, at full throttle, for as long as anything
 * stayed in the way. */
int SdlShipAvoidsCollisions(short obj)
{
    if (obj != 0 || g_bJumpSequenceActive == 0)
        return 1;
    clear_alert(0);
    return 0;
}

/* warp, before it takes an object for the jump's flash: with none free the
 * ship itself became the flash, so remove dust, debris, a shot or an
 * explosion. */
void SdlFreeObjectForJumpFlash(short ship)
{
    static const short expendable[] = {
        OBJECT_CLASS_DUST, OBJECT_CLASS_DEBRIS, OBJECT_CLASS_PROJECTILE,
        OBJECT_CLASS_EXPLOSION
    };
    size_t kind;
    short obj;

    if (ship != 0 && (g_bJumpSequenceActive == 0 || ship != g_nYourWingman))
        return;
    for (obj = 10; obj <= SPACE_LAST_MOVING_OBJECT; obj++) {
        if (g_aeObjectClass[obj] == OBJECT_CLASS_NULL)
            return;
    }
    for (kind = 0; kind < SDL_arraysize(expendable); kind++) {
        for (obj = 10; obj <= SPACE_LAST_MOVING_OBJECT; obj++) {
            if (g_aeObjectClass[obj] == expendable[kind]) {
                remove_object(obj);
                RecordCannedSceneObjectEvent(obj, 1);
                return;
            }
        }
    }
}

/* new_sphere_shapes frees the slots of types the next nav point does not
 * preload, while ships of those types may stay in the sphere and would take
 * the next type's records. Prefer a free slot no object uses; keep
 * get_shape_slot's choice when every free slot is used. */
short SdlUnclaimedShapeSlot(short slot)
{
    short candidate;
    short obj;

    for (candidate = 0; candidate < 5; candidate++) {
        if (g_aObjectResourceSlots[candidate].resourceType != -1)
            continue;
        for (obj = 0; obj < SPACE_OBJECT_COUNT; obj++) {
            if (g_aeObjectClass[obj] >= OBJECT_CLASS_MISSILE &&
                g_acObjectType[obj] == candidate)
                break;
        }
        if (obj == SPACE_OBJECT_COUNT)
            return candidate;
    }
    return slot;
}
