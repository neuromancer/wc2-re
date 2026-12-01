## Project

This repository holds the reconstructed source of **Wing Commander II** as shipped in
*Wing Commander: The Kilrathi Saga* (1996), the Win32 port of the 1991 DOS game, and
an SDL2 port that runs it, with both *Special Operations* expansions, on modern
systems.

- **The original game**: `src/*.c`, `src/*.cpp`, `src/raster.asm`, `src/ix/` and the
  headers in `include/`. They rebuild `WC2.EXE` byte for byte with the original
  toolchain: Microsoft Visual C++ 4.1 under wibo, and UASM for the hand-written
  raster library. The retail executable is a debug build, so its `assert()`s, the
  MSVC debug heap and the `\\.\MONODEBG.VXD` channel are original behaviour, not
  artifacts to remove.
- **The SDL2 port**: the same sources compiled with `SDL_PORT` defined, together
  with the port's own code in `src/port/`. It also plays both expansions, whose
  Kilrathi Saga executables are WC2's engine with small changes; the port follows
  them where `g_nSdlCampaign` says an expansion is running.

## Building and checking

    make                 # WC2.EXE, checked against the retail SHA-256
    make verify-hash     # the same check; it must print "WC2.EXE: OK"
    make modern          # the SDL2 port, out-modern/wc2-modern
    make modern-gui      # the SDL2 port with its Slint launcher
    make check-fuzz      # the libFuzzer flight fuzzer (fuzz/README.md)
    make run-original    # the retail WC2.EXE in DREAMM
    make run             # the rebuilt WC2.EXE in DREAMM

Run `make verify-hash` after any change the Win32 build can see. Build `modern` and
`modern-gui` after any change to code the port compiles.

Game data, disc images, MT-32 ROMs and the retail executable are never committed;
they live in the ignored `data/`.

## The original game

`WC2.EXE` must stay byte-identical. The original files change only for the port
(inside `#ifdef SDL_PORT`) or for a change that keeps the hash.

- Never split, merge, reorder or reformat an original file, and never add one; new
  code goes in `src/port/`. The link order fixes every address: the units in
  `SRCS_ORDERED_CORE` and the ix library lists in the Makefile, and the functions
  inside each file, are in the original's order.
- Keep every `/* Function start: 0x... */` annotation on a function and every
  `/* 0x004xxxxx */` address comment on a global.
- MSVC 4.1's output depends on more than the code. A prototype added to a shared
  header, or the prototypes in `include/functions.h` put in another order, can
  move an operand or a stack slot in an unrelated unit, and LINK lays out
  a unit's common globals by their identifiers' hash keys, so a global's spelling
  places it. Put what the port adds to an original file or header inside
  `#ifdef SDL_PORT`, and let `make verify-hash` decide.
- The `ix_log_printf` calls in `src/ix/` pass the retail file names and line
  numbers as literals. Keep them.
- The game core is C, ported from 16-bit DOS code, so most game state is `short`;
  keep the types. Only `src/ix/`, `console.cpp`, `debug.cpp`, `dib.cpp`,
  `stream.cpp` and `sound.c` (compiled with `/TP`) are C++; only `console.cpp` uses
  C++ exception handling (`/GX`).
- String literals were not merged (`/Gf` is off): write each literal at its own
  site.
- `bin/extractRasterLibrary.py` generates `src/raster.asm` and holds its names and
  comments: change the script and regenerate rather than edit the file.
- Function names are the developers' own where the binary's strings state them;
  the others describe what the function does.

### Style of the original files

An `SDL_PORT` block follows the format of the file around it. The files share:

- 4-space indentation, no tabs, a function's braces on lines of their own and other
  braces on the line they open, one statement per line, and never a function body
  on the line of its signature.
- Struct members by field name; an unknown member is `field_<offset>`. No raw
  `*(short *)(p + 0xE)` where a field will do.
- Globals named `g_<hungarian><Name>` (`g_nCurrentNavPoint`, `g_aeObjectClass`),
  with a numeric prefix (`g_1_...`) where two would share a name, and the retail
  address in a comment after each declaration. Rename a symbol at every use; never
  add an alias `#define`.
- In `src/ix/`, class members are named without `this->`.
- `include/game.h` reaches every unit: the game's types and constants are in
  `include/game_data.h`, globals used by several units in `include/globals.h`, the
  reconstructed functions in `include/functions.h`, and the few callees with no
  source here in `include/externs.h`.

## The SDL2 port

Port code lives in `src/port/`, one directory per job, as in wc1-re and on the model
of ScummVM's structure. Port files may be split, merged and moved freely.

| Directory | Owns |
| --- | --- |
| `platform/` | Program entry and options, C runtime and Win32 stand-ins, timers, threads, settings (`wc2-modern.cfg`) |
| `graphics/` | Frame presentation, the OpenGL renderer, the raster library's C counterparts, Smooth spaceflight |
| `input/` | Host events, keyboard and mouse, joysticks and gamepads, rebinding tables |
| `audio/` | Mixing and wave sounds, OriginFX and AdLib, MT-32 |
| `game/` | What the port adds to WC2's data and behaviour: packet loading, data and cutscene patches, campaigns and the expansions, fixes of the original's bugs, difficulty, translations |
| `launcher/` | The Slint launcher (C++) |

- Original files reach the host only through port functions; SDL calls stay in
  `src/port/`.
- An `SDL_PORT` block in an original file is a call into the port, or a short
  behaviour fix that names its reason: an issue number, or the expansion
  executable's address it follows. Longer logic belongs in `src/port/`.
- A port file keeps its state `static` and declares what it offers in a header
  beside it (`joystick.c`, `joystick.h`). It does not reach into another file's
  state. `include/sdl_port.h` includes these headers for the original files;
  `include/game.h` includes it for the port only, and it stops with `#error`
  elsewhere. `platform/win32.h` holds the Win32 types and functions the game
  uses, and `platform/compat.h` the C runtime's. Files split from one share
  functions, not state, through an `_internal.h` header
  (`graphics/video_internal.h`, `input/joystick_internal.h`).
- A header compiles on its own: it includes what it uses and forward-declares
  the game's structs. Its guard is `SDL_PORT_<NAME>_H`.
- Names: keep existing names. New port functions take the `Sdl` prefix and
  PascalCase, like the names around them.
- Format: as the original files.
- Include another area's header by its path from `src/port/`
  (`"graphics/video_internal.h"`); the launcher's C++ reaches them relatively.
- A launcher option is defined once, in `platform/options.c`: its settings key,
  its field in `SdlLauncherOptions`, its values and its command line.

### Threads

Everything runs on the main thread except these:

- **The audio callback** (`SdlAudioCallback`, `audio/audio.c`), on SDL's audio
  thread, holds the ix mixer's critical section (`g_7_csMixer`) and mixes the
  ix voices and streams, then OriginFX's music and sound effects. Those and
  their AdLib and MT-32 synthesizers are shared under `g_pSdlDosMusicMutex`
  (`audio/music.c`).
- **The ix mixer thread** (`ix_mixer_thread_proc`, through the `CreateThread`
  stand-in in `platform/thread.c`) only opens and closes that audio device.
- **The ix streamer thread** (`ix_streamer_thread_proc`, `src/ix/thread.cpp`)
  reads the speech in STREAMS into a stream's buffer. The streamer's state
  is under `g_1_csStreamer`, its file queue under
  `g_csStreamerFileFifo`, and each stream's buffer positions under the
  stream's own critical section, which the mixer takes too.
- **The frame timer** (`platform/timer.c`), on SDL's timer thread, runs the
  original `FrameTimerCallback`, which clears `g_5_nFrameTimerWaitTicksValue`.

New state that one of these reads needs the same lock as its neighbours.

## Comments

Keep comments clean and lean, as ScummVM does. This holds for port files and for
`SDL_PORT` blocks in original files.

- A comment says what the code does, or why, in a line or two. It is not a report:
  no measurements, levels, timings, investigations, alternatives tried or history.
  Those belong in commit messages and issues.
- Comment only what the code cannot say for itself. Point to an issue (`#9`) rather
  than retell it.
- A file's header says what the file is for, in a few lines.
- For example, not a page of capture timings above the title's frame rates, but
  `/* The title's loops have no clock, so the port paces them. */`.

## Behaviour

- Same game, same behaviour: the port plays the same whichever release's data it
  runs (DOS or Kilrathi Saga); only the data formats differ. The Kilrathi Saga
  executable is the reference.
- A bug the original shares is fixed in the port, under `SDL_PORT`, rather than
  kept.
- Behaviour changes only when a change says so. A restructuring change carries no
  feature.
