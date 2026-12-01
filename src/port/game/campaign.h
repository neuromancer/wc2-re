/* The campaign being played: WC2 or a Special Operations expansion
 * (campaign.c). */
#ifndef SDL_PORT_CAMPAIGN_H
#define SDL_PORT_CAMPAIGN_H

#ifdef __cplusplus
extern "C" {
#endif

extern int g_nSdlCampaign;
extern short g_bSdlScriptedDeath;
int SdlIsDepartingCommContact(short ship);
int SdlShipViewCount(short resourceType);
const char *SdlCampaignPath(const char *path);
int SdlSelectCampaign(int campaign);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_CAMPAIGN_H */
