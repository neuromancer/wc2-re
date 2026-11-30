/* Corrections to the game's data, made as it loads (data_patches.c). */
#ifndef SDL_PORT_DATA_PATCHES_H
#define SDL_PORT_DATA_PATCHES_H

struct PacketSectionHandle;

#ifdef __cplusplus
extern "C" {
#endif

int SdlPatchPacketSection(const char *filename, short section,
                          struct PacketSectionHandle *handle);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_DATA_PATCHES_H */
