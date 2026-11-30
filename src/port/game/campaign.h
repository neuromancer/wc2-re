/* Campaigns and the expansions, pilot imports, the Continue prompt and fixes
 * of the original's bugs (campaign.c). */
#ifndef SDL_PORT_CAMPAIGN_H
#define SDL_PORT_CAMPAIGN_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

extern int g_nSdlCampaign;
extern short g_bSdlScriptedDeath;
int SdlConfirmContinueOverwrite(void);
int SdlIsDepartingCommContact(short ship);
/* Fixes of the original's own bugs, shared by WC2 and both expansions in
 * their DOS and Kilrathi Saga releases (issue #9). */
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
int SdlShipViewCount(short resourceType);
short SdlUnclaimedShapeSlot(short slot);
const char *SdlCampaignPath(const char *path);
int SdlSelectCampaign(int campaign);
int SdlTryImportExpansionPilot(void);
/* WC1's saved games for the personnel database's transfer (issue #71). */
char *SdlLegacyGameDataPath(int dosVersion);
int SdlFindLegacyGameData(int dosVersion, const char *preferences,
                          const char *install, char *result, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_CAMPAIGN_H */
