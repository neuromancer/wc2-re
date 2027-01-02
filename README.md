# Wing Commander II source reconstruction and SDL2 port

This project recreates the source of **Wing Commander II** as shipped in *Wing
Commander: The Kilrathi Saga* (1996). The rebuilt `WC2.EXE` matches the
original byte for byte.

It also provides a native port for Windows, Linux, and macOS that plays the
Kilrathi Saga version, both *Special Operations*, and the original DOS release,
with saved games the original can read.

No original game data is included.

Browse the [reconstructed source](https://neuromancer.github.io/wc2-re/), with
assembly listings and searchable references.

Players and modders are invited to discuss wc2-re in the `#wc1-re` channel of
the [Wing Commander Dev Discord](https://discord.gg/p8aKxvWKq).

If you find this project useful, you can [support its development through
GitHub Sponsors](https://github.com/sponsors/neuromancer).

## Supported releases

- *Wing Commander: The Kilrathi Saga* (1996), with *Special Operations 1* and
  *2*
- *Wing Commander II: Vengeance of the Kilrathi: 35th Anniversary Edition*,
  from GOG and Steam: both its Kilrathi Saga and DOS versions
- *Wing Commander II* for DOS (1991), with both *Special Operations*, the
  speech pack and the German translation patch

## Screenshots

With the enhanced renderer and the double-resolution HUD text.

<h3 align="center">Wing Commander II and Special Operations 2</h3>

| [![A Kilrathi pilot's taunt over the radio, in a Broadsword's cockpit](screenshots/wc2-kilrathi-taunt.png)](screenshots/wc2-kilrathi-taunt.png) | [![The Morningstar's cockpit in Special Operations 2, with a Gothri locked near a ringed planet](screenshots/so2-morningstar-cockpit.png)](screenshots/so2-morningstar-cockpit.png) | [![The rear view from a Rapier, with fighters on its tail](screenshots/wc2-rapier-rear-view.png)](screenshots/wc2-rapier-rear-view.png) |
| --- | --- | --- |

## Download and play

Get the package for your platform from
[GitHub Releases](https://github.com/neuromancer/wc2-re/releases):

- **macOS 15 or later:** open the `.dmg` for Apple Silicon (`arm64`) or Intel
  (`x86_64`) and drag **Wing Commander II** into **Applications**.
- **Windows:** run the `-setup.exe` installer.
- **Steam Deck / Linux:** install the `.flatpak` with
  `flatpak install --user ./downloaded.flatpak`, then add **Wing Commander II**
  to Steam as a non-Steam game.
- **Portable ZIPs** for Windows, macOS and Linux: extract and run.

Game data is not included. Open the app, pick a detected installation or use
**Add path…** to select the game's folder (a Steam or GOG copy's main folder,
or any folder containing `GAMEDAT`), then select **Start WC2**.

- **Special Operations:** **Start SO1** and **Start SO2** appear when the
  expansions are installed. Each keeps its own saved game (`SAVEGAME.SO1`,
  `SAVEGAME.SO2`), and a new campaign offers to bring over the pilot of the
  previous game's Continue checkpoint.
- **Languages:** **Español** and **Polski** are in the launcher's
  **Language** menu, with both *Special Operations* in Polish; see
  [translations](translations/README.md). A DOS installation patched with the
  German translation plays in German.
- **Music and sound:** the Kilrathi Saga's digital music and effects, or the
  DOS ones on an AdLib or a Roland MT-32. With the digital music, the
  expansions' own songs, which the Kilrathi Saga has no recordings of, play
  from their DOS scores.
  For the MT-32, select a folder with your own ROM files under
  **MT-32 ROMs…**. The DOS speech pack plays when it is installed.
- **Wing Commander I pilots:** as in the original, a new game can transfer a
  WC1 pilot, from the saved games of
  [wc1-re](https://github.com/neuromancer/wc1-re), or of a Kilrathi Saga or
  DOS WC1 installed beside this one.
- **Continue:** the game saves a Continue checkpoint by itself, and a new
  campaign asks before overwriting it.

## Improvements

- A resizable window, fullscreen, aspect-correct 4:3 presentation, and
  screenshots.
- Gamepads, flight sticks, the Steam Deck and the Steam Controller, with
  rumble and WCAT-style four-button controls; the launcher shows every
  binding, changes them, and calibrates the joystick.
- Fixes to the original's bugs, such as the Kilrathi Saga's missing planets,
  cloaked ships that never decloak, and a death during a jump that left the
  controls dead; see the
  [Original bugs](https://neuromancer.github.io/wc2-re/original_bugs.html).
- Subtitles for spoken radio messages, captions in voiced cutscenes, sound
  effects panned with the camera, the mouse wheel on the throttle, and WC2's
  orchestral startup, restored.
- A game speed choice: **Normal** (20 FPS), **Slow** (15 FPS, the Kilrathi
  Saga's pace), or `[` and `]` in flight.
- Optional extras:
  - Enhanced OpenGL: an enhanced renderer that draws ships at full resolution
  - Hi-res HUD fonts: draws the HUD's text at double resolution, in Trov's
    double-resolution cockpit font for English
  - EGA colours: makes the game use the 16-colour EGA palette
  - Smooth spaceflight: interpolates the movement of ships for smoother display
  - Smooth mouse-steering: smoothes out the mouse steering by introducing more
    intermediate turning speed steps
  - Balanced difficulty: disables the game's internal dynamic difficulty scaling
    and fixes the difficulty level to 5 (instead of the dynamic 0 to 10)
  - Cheat mode: makes you invulnerable (but sets your name to CHEATER)

## Controls

| Shortcut | Action |
| --- | --- |
| `Cmd+Enter` (macOS), `Alt+Enter` (Windows, Linux) | Toggle fullscreen |
| `Cmd+S` (macOS), `Alt+S` (Windows, Linux) | Save a screenshot: to the Desktop on macOS, else to *Wing Commander Screenshots* in Pictures |
| `Cmd+Q` (macOS) | Quit the game |
| `Esc` (spaceflight) | Close communications, or pause |
| `Esc` (autopilot fly-by) | Skip the fly-by |
| `[` / `]` (spaceflight) | Slow the game down / speed it up |
| Mouse wheel (spaceflight) | Change speed |
| Gamepad Start / Back (spaceflight) | Pause / cycle the views |
| Gamepad in text fields, such as the pilot's name | ↑/↓ choose a letter, → or A keeps it, ← or B deletes, LB/RB jump between letters and digits, Y changes case, Start accepts and Back cancels |
| `Ctrl+J` or `Alt+C` (menus, spaceflight) | Calibrate the joystick |

The launcher's **Joystick** and **Keyboard and mouse** tabs show every binding
and change them. In the **Custom** control mode, any gamepad or flight stick
input can take any flight action. The **Steam Deck** mode follows the layout
from [#66](https://github.com/neuromancer/wc2-re/issues/66), with the rear
buttons mirroring the D-pad. The **Steam Controller** mode shares it, with the
right pad for yaw and pitch, B for the next target, and the grips mirroring the
left pad's ← and →; without Steam, the game reads the controller itself.

## Command line

With any option, the game starts at once from the folder it is run in;
`--gui` opens the launcher first.

| Option | Effect |
| --- | --- |
| `--gui` | Open the launcher first |
| `--fullscreen`, `--windowed` | Display mode |
| `--campaign=so1`, `so2` | Start a *Special Operations* campaign |
| `--language=es`, `pl` | Spanish or Polish text |
| `--music=` and `--sound=` with `default`, `adlib` or `mt32` | Music and sound effects |
| `--mt32-roms=DIR`, `--mt32-model=ID`, `--mt32-check` | MT-32 ROM folder and set, and a report of what the folder holds |
| `--flight-fps=N` | Spaceflight frame rate, 8 to 32 |
| `--enhanced`, `--hires-hud`, `--interpolate`, `--ega` | Enhanced renderer, double-resolution HUD text, Smooth spaceflight, EGA colours |
| `--balanced-difficulty`, `--cheats` | Balanced difficulty, cheat mode |
| `--smooth-mouse` | Smoother mouse steering in flight for player ships |
| `--joystick-mode=original`, `4button-2axis`, `4button-4axis`, `custom`, `steam-deck`, `steam-controller` | Joystick layout |
| `--joystick-axes=twin-stick-roll`, `twin-stick-yaw`, `hotas-yaw`, `hotas-roll`, `linear-throttle`, `rudder-yaw`, `rudder-roll` | Joystick axes |
| `--joystick-dead-zone=N`, `--joystick-rumble`, `--joystick-debug` | Dead zone (0 to 33%), rumble, and diagnostics on stderr |
| `-f`, `-c` | The original's frame-rate counter and cockpitless view |

## Co-op over the network

A port built with `MODERN_NET=1` flies co-op missions with the Wing Commander
II multiplayer of [dosbox3d](https://github.com/fireflyk64/dosbox3d), native
or [in the browser](https://fireflyk64.github.io/dosbox/): it speaks the same
messages, so any mix of them can share a game. The host's game runs the
mission. A guest flies the mission's wingman where the story has one; in the
missions the story flies alone it is the **gunner** in the leader's turrets
(a Broadsword's or a Sabre's), or else a **drone** that rides behind the
leader as its copilot: Up and Down move the leader's shields to the rear and
the front, the fire key moves shields into the guns, Return the guns into the
weaker shield, and `+` and `-` set the leader's speed (`/chase` in the chat
lets it fly free, and back). As in dosbox3d, the settings are environment
variables, which the launcher's **Multiplayer** tab and the `--room`,
`--host-game` and `--join` options also set. The tab joins a room before the
game, shows who is in it, browser players too, with a chat, and the public
lobby the browser pages share:

| Variable | Effect |
| --- | --- |
| `WCROOM=code` | Meet in a lobbylink room (4 to 64 letters, digits, `-` or `_`); the first in hosts. Browser players can only meet this way |
| `WCHOST=address` | Join the game hosted at that address over TCP |
| `WCNET=1` | Host over TCP |
| `WCPORT=port` | The TCP port, 13255 by default |
| `WCPASSWORD=text` | The game's password (up to 64 characters): a host turns away a guest with another, or with none |
| `WCNET_PAUSE=forever` | The host waits for a paused pilot as long as their game runs; unset, five minutes |
| `WCPLAYERS=n` | The seats of a room this game creates: 2, or 3 |
| `WCLOBBY=url` | The lobby server, https://pqrstuvw.xyz/lobbylink by default |
| `MIS=n`, `SERIES=n` | Fly that mission of the campaign at once, from its barracks |
| `WCCALLSIGN`, `WCLASTNAME`, `WCFIRSTNAME` | The pilot's names |
| `WCSEAT=drone` or `gunner` | On the host: the guest's seat, whatever the mission has (for tests) |

The players meet at **Fly mission** in the barracks: the guest takes over the
host's campaign record there, so that its briefing and its mission are the
host's. A wingman's landing is its own (the host flies on until it lands too);
the host's landing, and any pilot's death or ejection, end the mission for
everyone; a gunner's or a drone's ending ends only its own flight. A
mission picked by number flies a campaign of its own, which leaves the
pilot's Continue save alone. In flight, `0` opens a chat line; on the host,
`/rocks`, `/bumps` and `/latency` change those settings.

## Build from source

```sh
git submodule update --init --recursive
make -j modern-gui
```

The native port uses the `sdl2-re` submodule for SDL input, audio output, synchronization,
graphics helpers and launcher controls. The submodule tracks `main`. To advance it to the
latest shared revision, run `git submodule update --remote sdl2-re`. [Shared library](https://github.com/neuromancer/sdl2-re)

This needs Python 3, a C/C++ compiler, the SDL2 and LZO2 development packages,
CMake 3.21+, Rust 1.92+, and a C++20 compiler; the game is written to
`out-modern/`. `make -j` rebuilds the original `WC2.EXE` with Microsoft Visual
C++ 4.1 under [wibo](https://github.com/neuromancer/wibo), and fails unless it
matches the original.

On Debian and Ubuntu, the packages are:

```sh
sudo apt install build-essential cmake python3 pkg-config libsdl2-dev \
    liblzo2-dev libfontconfig1-dev libdbus-1-dev        # make modern-gui
sudo apt install clang lld libclang-dev ninja-build curl  # make (WC2.EXE)
```

`make modern MODERN_NET=1` (or `modern-gui`) adds co-op from the
[wc1-re-mp](https://github.com/fireflyk64/wc1-re-mp) submodule, whose rooms
need CMake; `make check-net` checks its codec against WC2's messages as
dosbox3d encodes them, and `make check-fuzz-net` fuzzes its session with
another player's messages in the first mission, the host's briefings among
them.

`make check-fuzz` fuzzes spaceflight ([fuzz/README.md](fuzz/README.md)), and
`make site` builds the source browser (Doxygen 1.18.0, `unifdef` and Pygments).

## Acknowledgements

Special thanks to:

- [Origin Systems](https://en.wikipedia.org/wiki/Origin_Systems), who created
  *Wing Commander II* and developed its *Kilrathi Saga* port;
- [Electronic Arts](https://www.ea.com/) for publishing *Wing Commander: The
  Kilrathi Saga* and releasing *Wing Commander II: Vengeance of the Kilrathi:
  35th Anniversary Edition*;
- digital game stores ([GOG](https://www.gog.com/en/game/wing_commander_ii_vengeance_of_the_kilrathi_35th_anniversary_edition) and
  [Steam](https://store.steampowered.com/app/2008730/Wing_Commander_II_Vengeance_of_the_Kilrathi_35th_Anniversary_Edition/))
  for keeping *Wing Commander II* readily available;
- AllTinker for the [W.C.A.T. overhaul](https://alltinker.itch.io/wcat), whose
  fixes and analysis of the DOS release have been valuable references;
- the [WCDX project](https://github.com/Bekenn/wcdx) for its pioneering
  compatibility work on the *Kilrathi Saga* release;
- L@Zar0 for creating the Spanish translation and darkpadawan for reviewing
  its text, shared under the [upstream GPL v3.0 notice](translations/upstream/Leeme.txt);
  their Spanish version was also the base of the Polish translation;
- paxiu1984 for creating the Polish translation of *Wing Commander II* and
  both *Special Operations*, shared under its
  [upstream GPL v3.0 notice](translations/upstream/Polish-credits-and-license.txt),
  and the [clandlan.net](https://www.clandlan.net/) and
  [wcnews.com](https://www.wcnews.com/) communities that tested it;
- Aaron Giles for the [DREAMM emulator](https://dreamm.aarongiles.com/), used
  to run and study the original release, and
  [ymfm](https://github.com/aaronsgiles/ymfm), which powers the SDL2 port's
  AdLib emulation;
- the [Munt project](https://github.com/munt/munt), whose libmt32emu
  (LGPL-2.1 or later) emulates the Roland MT-32 and CM-32L;
- the [ScummVM project](https://www.scummvm.org/), whose code inspired the
  SDL2 port's patterns, code quality and formatting;
- Trov for the [double-resolution cockpit font](third_party/double-resolution-cockpit-font/README.md)
  (CC BY 4.0) that the hi-res HUD shows cockpit text in; and
- DaisenryakuFan for providing very advanced source reconstructions for the DOS
  releases of several *Wing Commander* titles.

## License

See [LICENSE](LICENSE). OpenAI Codex and Anthropic Claude were used during the
reconstruction.
