/* Fixes of the original's own bugs, shared by WC2 and both expansions in
 * their DOS and Kilrathi Saga releases (fixes.c, issue #9 and others). */
#ifndef SDL_PORT_FIXES_H
#define SDL_PORT_FIXES_H

#ifdef __cplusplus
extern "C" {
#endif

void SdlLimitShipCloak(short ship);
int SdlShipCloakRecharged(short ship);
void SdlResetShipCloakRecharge(short ship);
int SdlObjectiveIsPendingReturn(short objective);
void SdlNoteQueuedSceneNavPoint(int mode);
int SdlQueuedSceneIsHere(void);
/* Ships sent home. */
void SdlLandShipAtHome(short obj);
void SdlReachAbsentHome(short obj);
/* Fixes of the star-system jumps. */
int SdlStarSystemJumpHasDestination(void);
int SdlShipAvoidsCollisions(short obj);
void SdlFreeObjectForJumpFlash(short ship);
short SdlUnclaimedShapeSlot(short slot);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_FIXES_H */
