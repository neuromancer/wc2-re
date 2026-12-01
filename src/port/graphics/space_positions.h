/* Where the enhanced renderer draws space objects (space_positions.c). */
#ifndef SDL_PORT_SPACE_POSITIONS_H
#define SDL_PORT_SPACE_POSITIONS_H

#ifdef __cplusplus
extern "C" {
#endif

void SdlEnhancedObjectPosition(short object, float *x, float *y);
void SdlPlaceThruster(short child, short owner, short angle, int right, int up);

#ifdef __cplusplus
}
#endif

#endif /* SDL_PORT_SPACE_POSITIONS_H */
