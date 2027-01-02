/* The SDL2 port's declarations, for the original game's files. Each port
 * file declares what it offers in a header beside it. */
#ifndef SDL_PORT_H
#define SDL_PORT_H

#ifndef SDL_PORT
#error "sdl_port.h is only for the SDL_PORT build"
#endif

#include "platform/win32.h"
#include "platform/timer.h"
#include "platform/launcher.h"
#include "input/input.h"
#include "input/events.h"
#include "input/flight_input.h"
#include "input/mouse_steering.h"
#include "input/joystick.h"
#include "input/pad_controls.h"
#include "input/pad_text.h"
#include "input/rumble.h"
#include "input/keymap.h"
#include "graphics/video.h"
#include "graphics/video_state.h"
#include "graphics/space_positions.h"
#include "graphics/interpolation.h"
#include "graphics/raster.h"
#include "graphics/hires_hud.h"
#include "audio/audio.h"
#include "audio/mt32.h"
#include "audio/originfx.h"
#include "audio/music.h"
#include "audio/wave.h"
#include "game/resources.h"
#include "game/data_patches.h"
#include "game/translation.h"
#include "game/campaign.h"
#include "game/fixes.h"
#include "game/pilot_import.h"
#include "game/saves.h"
#include "game/cutscene.h"
#include "game/difficulty.h"
#include "game/fmtowns.h"
#include "game/towns_text.h"
#include "net/net.h"
/* Last, so that its C runtime renamings reach none of the declarations
 * above. */
#include "platform/compat.h"

#endif /* SDL_PORT_H */
