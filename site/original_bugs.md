# Original bugs {#original_bugs}

Bugs of the original game and its data. This source keeps them, since it
rebuilds `WC2.EXE` byte for byte; the SDL2 port fixes the ones listed here.
Unless an entry says otherwise, Wing Commander II and both Special Operations
have the bug, in the DOS release and the Kilrathi Saga alike. An entry's origin
is where the bug was first described or fixed.

## Planets never appear in the Kilrathi Saga {#bug_planets_as_stars}

draw_sorted_objects_to_buffer() draws each planet as it draws stars and dust,
with a frame of the star field's shape instead of the planet's own, so space has
no planets. The Kilrathi Saga has this bug.

**How to reproduce:** fly to a nav point with a planet. Space shows stars but no
planet.

**How it was fixed:** by drawing planets with their own shapes, scaled like
ships.

**Origin:** [wcdx](https://github.com/Bekenn/wcdx)

## Distant ships grow in jumps {#bug_ship_scale_steps}

transform_objects_to_your_view() scales each object by a ratio that DivideFixed()
cuts to eight fraction bits, so a distant ship keeps its size while it
approaches, then jumps: the Concordia grows by a third at 11 km and by a
quarter at 9 km. Only the Kilrathi Saga has this bug; the DOS release scales
smoothly ([#62](https://github.com/neuromancer/wc2-re/issues/62)).

**How to reproduce:** fly towards a capital ship from far away and watch its
size.

**How it was fixed:** by taking the same scale without cutting the ratio.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## Cockpit damage shows only once {#bug_cockpit_damage}

explosion_draw() and DrawPendingCockpitDamage() free the cockpit's damage sheet
after drawing a hit, and cockpit_explosion() frees the explosion's animation
after it plays. The sheet loads once a flight and the animation once a session,
so later damage leaves no mark and no explosion, and the marks already made
vanish when the cockpit is drawn again. The Kilrathi Saga has this bug; the DOS
release was not checked.

**How to reproduce:** let the cockpit be damaged twice in one flight. Only the
first damage shows, and looking back and forward again clears it.

**How it was fixed:** by keeping the sheet for the whole flight and the
animation for later hits.

**Origin:** [wcdx](https://github.com/Bekenn/wcdx)

## Keyboard steering lags, then jerks {#bug_keyboard_steering}

The Kilrathi Saga steers from key events: each press, and each repeat the system
sends, turns one step harder, and nine steps make a full turn. A held key turns
one step, waits out the keyboard's repeat delay, then reaches a full turn within
a few frames. Releasing any key levels every axis. The DOS release reads the
held keys every frame
([#67](https://github.com/neuromancer/wc2-re/issues/67)).

**How to reproduce:** hold an arrow key: the turn starts slowly, then jumps to
full speed. Hold Down and Right, then let go of Down: the ship stops turning.

**How it was fixed:** by reading the held keys every frame in player_input(), as
Wing Commander I's Kilrathi Saga build does: a held key turns one step harder
each frame, and a released one levels only its own axis.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## Steering puts out the afterburner and silences the guns {#bug_held_keys}

In flight the Kilrathi Saga acts on one key a frame, the one its latest key
event named, and the system repeats only the key pressed last. A held gun,
afterburner or throttle key acts on its press, waits out the repeat delay, and
stops for good when another key goes down, so steering with the arrow keys
silences the guns and puts out the afterburner
([#6](https://github.com/neuromancer/wc2-re/issues/6)). The DOS release was not
checked.

**How to reproduce:** fire with the space bar, or light the afterburner with
Tab, and steer with an arrow key.

**How it was fixed:** by acting on these keys every frame they are held; a tap
of + or - still moves the throttle one step.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## Radio shortcuts fail or fire again {#bug_radio_shortcuts}

MainWindowProc() clears the flags of all six Alt+letter radio shortcuts when
any key comes up while Alt is held, and HandleSpaceFlightControls() remembers
one last command for all six. A shortcut can do nothing, or a held one can fire
again after another, so the wingman switches between breaking to attack and
forming on the player with no order given
([#7](https://github.com/neuromancer/wc2-re/issues/7)). The Kilrathi Saga has
this bug; the DOS release was not checked.

**How to reproduce:** in a fight with a wingman, give orders with the Alt+letter
shortcuts in quick succession. Some do nothing, and the wingman changes orders
on its own.

**How it was fixed:** by keeping each shortcut's press until the flight
controls read it, and remembering each command's hold apart.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## Guns keep firing after a mouse click {#bug_mouse_fire}

In flight a mouse press holds down Space for the guns, or Enter for a missile
when both buttons are down. player_input() lets go of that key only on a frame
with no mouse motion queued or with a key released, so after a click made while
steering, the guns fire until the mouse stops, and the next two-button press
fires no missile ([#61](https://github.com/neuromancer/wc2-re/issues/61)).

**How to reproduce:** steer with the mouse and click the left button without
stopping the mouse.

**How it was fixed:** by letting go of the key once a button that chose it is
up.

**Origin:** [WCAT](https://www.wcnews.com/chatzone/threads/wing-commander-a-t-wcat-dos-overhaul-mod-1-0-2-released.32327/page-9)

## Keys are lost while the mouse moves {#bug_input_queue}

GetNextInputEvent() returns the first queued mouse motion and empties the rest
of the queue, so whatever followed it in the same frame is lost. While the
mouse steers, most presses of Tab, C or the communication choices do nothing,
and clicks between two motions are lost too
([#63](https://github.com/neuromancer/wc2-re/issues/63)). The Kilrathi Saga has
this bug; the DOS release was not checked.

**How to reproduce:** steer with the mouse and press C. The communication menu
seldom opens.

**How it was fixed:** by dropping only a motion that a later one replaces.

**Origin:** [Wing Commander II's 35th Anniversary Edition](https://www.gog.com/en/game/wing_commander_ii_vengeance_of_the_kilrathi_35th_anniversary_edition)

## Mouse steering is off centre without the cockpit {#bug_mouse_centre}

player_input() centres mouse steering on the middle of the view's rectangle,
which in the cockpit is the reticle. The cockpitless view (F1) draws space over
the whole screen but keeps the reticle where it was, so flying straight needs
the pointer 31 pixels below it, and the first move after F1 jolts the pitch
([#72](https://github.com/neuromancer/wc2-re/issues/72)). The Kilrathi Saga has
this bug; the DOS release was not checked.

**How to reproduce:** press F1 in flight and hold the pointer on the reticle.
The ship pitches.

**How it was fixed:** by centring mouse steering on the reticle in every view.

**Origin:** [Wing Commander II's 35th Anniversary Edition](https://www.gog.com/en/game/wing_commander_ii_vengeance_of_the_kilrathi_35th_anniversary_edition)

## The autopilot fly-by plays at half speed {#bug_flyby_speed}

visit_the_cinema() draws the autopilot's fly-by without marking it as a space
frame, so dump_buffer_to_screen() presents each frame and the loop presents it
again, each time waiting out a frame period. The fly-by plays at half the
flight's frame rate, about ten frames a second for nine seconds. Only the
Kilrathi Saga has this bug.

**How to reproduce:** engage autopilot and watch the ships fly by.

**How it was fixed:** by marking the fly-by as a space frame, so each frame is
presented once.

**Origin:** [Wing Commander II's 35th Anniversary Edition](https://www.gog.com/en/game/wing_commander_ii_vengeance_of_the_kilrathi_35th_anniversary_edition)

## Steering in the cockpit slows the game {#bug_hand_present}

DrawPilotHandFrame() copies each new pose of the pilot's hand to the screen,
which presents a half-drawn cockpit and waits out a frame period before the
flight loop presents and waits again. Steering through the poses on consecutive
frames cuts the frame rate, and the game's speed with it, by up to a third. Only
the Kilrathi Saga has this bug.

**How to reproduce:** steer back and forth in the cockpit. The game slows while
the pilot's hand moves.

**How it was fixed:** by leaving the present to the flight loop.

**Origin:** [Wing Commander II's 35th Anniversary Edition](https://www.gog.com/en/game/wing_commander_ii_vengeance_of_the_kilrathi_35th_anniversary_edition)

## Cloaked ships stay cloaked {#bug_cloak}

A cloaked ship decloaks only when it fires (fire()). One that stops attacking,
or never gets a shot at an evading player, stays invisible for the rest of the
mission, and report_kilrathi_rout() still counts it as near, so autopilot is
refused ([#9](https://github.com/neuromancer/wc2-re/issues/9)).

**How to reproduce:** in a mission with Strakhas, evade them until they stop
attacking. They stay cloaked, and autopilot stays refused.

**How it was fixed:** by ending a cloak after a minute without firing, as a shot
ends it; the ship then waits half a minute before it can cloak again.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## Passing a nav point skips the later return to it {#bug_return_objective}

flag_reached() marks every objective within 1,500 m of the player as visited,
current or not, and set_next_destination() skips visited ones. A flight path
that comes back to a nav point loses its return when the player first passes
it ([#9](https://github.com/neuromancer/wc2-re/issues/9)).

**How to reproduce:** in Special Operations 1, series 1 mission 4, fly to Nav 1.
The nav computer then points at the other system instead of back to Rigel's
jump point, and autopilot answers "Jump Point".

**How it was fixed:** an objective still ahead on the flight path, with another
nav point between it and an earlier objective at the same place, is not visited
by passing it.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## A scene waiting for a fight plays after another one {#bug_queued_scene}

ProcessMissionWaveCommands() can queue a scene for when a nav point's fight is
over, but the scene stays queued after the player leaves, and
ProcessEnemyWaveCompletion() plays it when the next nav point is cleared of
Kilrathi ([#9](https://github.com/neuromancer/wc2-re/issues/9)).

**How to reproduce:** in Special Operations 2, series 2 mission 3, heed the
warning and leave Nav 3, then clear Nav 1. The bomb at Nav 3 kills the player
there.

**How it was fixed:** by playing a queued scene only when its own nav point is
cleared; it stays queued until then.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## A death during a jump leaves the controls dead {#bug_jump_after_death}

Only CompleteStarSystemJump() ends a star-system jump, so a player killed during
one leaves the jump running for the rest of the session. Every later flight
then skips HandleSpaceFlightControls(): no key works, the ship drifts to a stop
and the wingman flies off. The capital-ship AI also flies the player's
Broadsword and reads past its gun table.

**How to reproduce:** die during a jump, as in Wing Commander II's series 4
mission 4, jumping back from Nav 2 with a Kilrathi capital ship near, then
start another flight.

**How it was fixed:** by clearing the jump in init_mission().

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## A jump with no free object loses the ship {#bug_jump_flash}

warp() takes an object for the jump's flash. With all of them in use, it turns
the jumping ship itself into the flash. The player's jump then never ends: the
ship vanishes and the controls stay off. A wingman jumping along becomes the
flash in turn and is lost.

**How to reproduce:** hard to see in play: it needs every object in use when a
jump starts, as in a large fight.

**How it was fixed:** by removing dust, debris, a shot or an explosion to make
room for the flash.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## A second jump goes past the nav points {#bug_jump_no_destination}

A jump's arrival point is a jump point too, and the new system's jump drive is
unused, so TryBeginStarSystemJump() starts another jump there. With no active
nav point left in another system, CompleteStarSystemJump() takes nav point 10,
past the ten: the mission ships' records.

**How to reproduce:** in Wing Commander II's series 7 mission 1, jump to Nav 3,
then press `J` again once the jump point behind has been switched off.

**How it was fixed:** by answering "No jump point" when there is nowhere to
jump to.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## Something in the way holds up a jump {#bug_jump_collision}

During a jump the AI flies the player's ship, which cannot turn. regulate_turn()
still avoids collisions first, at full throttle, and returns before
prepare_for_jump() for as long as something stays in the way. With the wingman
close ahead, the player rams it until it blows up.

**How to reproduce:** start a jump with the wingman a little ahead.

**How it was fixed:** by not avoiding collisions with the player's ship during
its jump.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## A ship sent home steers by object -1 {#bug_coming_home}

cruise_home() turns a ship near its home's position to head home, and
coming_home() looks home up with find_ship_index(). When home is at another nav
point, that gives -1, and the ship steers by the position, speed and
orientation read from before the tables.

**How to reproduce:** in Wing Commander II's series 4 mission 3, make the return
jump to Nav 6: a Confed capital ship arriving there heads for the Concordia,
which is at Nav 0.

**How it was fixed:** a fighter lands, as it does at home, and a capital ship
stops.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## Ships change type when the nav point changes {#bug_resource_slot_reuse}

new_sphere_shapes() frees the resource slots of ship types the next nav point
does not preload and loads that nav's types into the lowest free slot, while
ships on a freed slot can still be there: explode() spares a Confed capital
ship with an ejection scene, and ships travelling with the player stay. A ship
reaches its type only through its slot, so it takes the new type's records,
and get_right_shape() loads a capital ship's views from a fighter's file.

**How to reproduce:** in Special Operations 1's first mission, fly to Nav 1
without autopilot with the Concordia in the rear view. The game stops with
"Sorry, an error has occurred while allocating memory".

**How it was fixed:** by removing the ships explode() leaves behind, and loading
a new type into a free slot that no ship uses.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## Capital ships fill the packet table {#bug_packet_handles}

load_ship() never marks a capital ship's slot as loaded, so load_all_slots()
fetches its 41 packets again at every nav point and loses the previous set, and
init_intelligence_data() never frees a small buffer. Their handles fill the
table of 4,096 until the game exits with "qq mem push overflow".

**How to reproduce:** fly about 50 missions with capital ships without
restarting the game.

**How it was fixed:** by keeping a slot that still holds the ship, and freeing
the buffer.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## A returning ace has no intelligence file {#bug_routed_wingman}

A routed ship that cruise_home() removes far from the player, or that lands at
home, is not recorded as gone, so the next set-up of its first nav point brings
it back; if the player's wingman is gone by then, it becomes the wingman.
Special Operations 1's aces with portrait 21 have no `INTEL.021` in any release,
so the game exits with a disk error.

**How to reproduce:** in Special Operations 1's series 4 mission 1, return to
the Olympus after Hobbes has died and Landis has fled or been sent home.

**How it was fixed:** by recording a routed ship as gone when it leaves, and
flying an ace without an intelligence file on its ship type's.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## The K'Tithrak Mang strike's minefields need missing art {#bug_minefield_art}

Navs 6 and 7 of Wing Commander II's series 8 mission 4, the two "Minefield"
nav points, preload `SHIP.V32`, which no release includes; every other
minefield uses hazards instead. The game exits with a disk error if the player
comes within 10,000 of either. Neither is on the flight path. Special Operations
1 likewise preloads the missing `SHIP.V37` at one Mines nav point.

**How to reproduce:** fly off course to Nav 6 or 7. Starting the DOS release at
Nav 6 (`WC2 Origin s8 m3 l as6`) stops with "ship.v32, packet 38".

**How it was fixed:** by leaving those preloads and ships out of the missions
as they load.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## One click skips two lines {#bug_click_skips_two}

MainWindowProc() counts a mouse button's press up and its release down, and
unlike a key's release, does not stop at zero. A cutscene takes and clears the
count at the press, so the release leaves -1, which reads as another press, and
the line after the clicked one is skipped too. The Kilrathi Saga has this bug.

**How to reproduce:** click through a cutscene's dialogue. Lines are often
skipped two at a time.

**How it was fixed:** by not counting a button's release.

**Origin:** [wcdx](https://github.com/Bekenn/wcdx)

## Escape is slow to end a cutscene {#bug_cutscene_escape}

RunCutsceneScript()'s waits for a timer, the next frame or a voice still loading
do not look for Escape, so it ends a cutscene only when the wait is over,
seconds later in a long shot
([#33](https://github.com/neuromancer/wc2-re/issues/33)). The Kilrathi Saga has
this bug; the DOS release was not checked.

**How to reproduce:** press Escape during a long, still shot of a cutscene.

**How it was fixed:** by ending each wait once Escape is pressed.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## Fighter cockpits float in space {#bug_cutscene_pacing}

A few cutscene shots move their objects once per presented frame while a 60 Hz
timer bounds the shot, and both releases present those frames as fast as they
draw them. At the Kilrathi Saga's 70 frames a second the shots overrun their
artwork: the flight shots of the player's fighter pan past the end of its hull
and leave the cockpit floating in space, Spirit's explosion in series 5 mission
3 starts about 100 pixels from her fighter, and Special Operations 2's
Morningstar flyby scrolls its star field off its tiles. The DOS release does the
same on a fast machine.

**How to reproduce:** watch a flight shot of the player's fighter, such as the
Sabre's in Wing Commander II's final mission. The hull stops short and the
cockpit floats alone.

**How it was fixed:** by data patches that set the cutscene's own frame delay
for each of these shots.

**Origin:** [wcdx](https://github.com/Bekenn/wcdx)

## The rescue scene hangs after a key press {#bug_pickup_scene}

RunCutsceneScript() skips the drawing of an animation that starts while a key
press skips the scene, so it never reaches its last frame, and a scene waiting
for it loops without reading input.

**How to reproduce:** in Special Operations 1's series 4 mission 2, press a key
at Nav 2 before the rescue scene's pickup animation starts.

**How it was fixed:** during a skip, an animation the script reaches ends as if
its last frame played.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## Enemy torpedoes take the player's lock {#bug_torpedo_lock}

fire_weapon() gives a torpedo the player's saved lock whenever the player is in
the torpedo view, whoever launches it. An enemy torpedo then flies at the
player's target, or at object -1 when no lock was saved.

**How to reproduce:** stay in the torpedo view while a Kilrathi ship launches a
torpedo.

**How it was fixed:** by giving the lock only to the player's own torpedo.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## The target display shows no shields in some ships {#bug_target_shields}

LoadShapeSet() stops at the first missing shape in a cockpit's list. Some ships'
cockpits have no weapon display, and the target display's shield indicator
comes after it, so it is never loaded
([#30](https://github.com/neuromancer/wc2-re/issues/30)).

**How to reproduce:** lock a target in such a ship. The target display shows
the ship but no shields around it.

**How it was fixed:** by loading the indicator on its own when the list stopped
before it.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## Ships drawn from freed packets {#bug_freed_packets}

When new_sphere_shapes() frees a slot under a ship that stays, the ship's engine
exhaust still points into the freed packet, and when it explodes,
Create_explosion_debris() takes its wing shape from past the slot table.
remove_object(), ShipExplosion() and the loops that release a nav point's ships
free a capital ship's view even when its slot preloaded it for every ship of
that type; the loops can free one twice.

**How to reproduce:** hard to see in play: the freed memory often still holds
the same shapes.

**How it was fixed:** by freeing only the packets a ship loaded itself, and
clearing what pointed into a freed slot.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## Sounds play from freed samples {#bug_freed_samples}

With more sounds than voices, stopping a playing sound hands its voice to a
waiting one. ix_system_delete_all_sounds() walks the playing sounds first, so
that one survives, still playing a sample that stop_all_sounds() frees next.
ix_dspv_clear_active() also stops a voice without the mixer's lock, so the
mixer may still read a sample being freed.

**How to reproduce:** hard to see in play: fire the guns, then engage
autopilot, with many sounds playing.

**How it was fixed:** by deleting the waiting sounds first, and taking the
mixer's lock.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)

## Sounds are stopped after they are freed {#bug_stale_sounds}

The speech's sound deletes itself when it stops. PlayRawSpeechBuffer() stops a
line that a new one interrupts and then releases its freed sound, and
stop_all_sounds() deletes every sound and then stops and releases the VDU
static's again. Only the Kilrathi Saga has this bug.

**How to reproduce:** hard to see in play: interrupt a voiced line with
another, or let a VDU show static before the sounds are stopped.

**How it was fixed:** by releasing the speech's sound only while it lives, and
forgetting the static's sound once every sound is deleted.

**Origin:** [wcdx](https://github.com/Bekenn/wcdx)

## Reads and writes just outside their tables {#bug_harmless_overreads}

Many routines reach just outside their tables, most often for object -1 when a
ship has no target: fire() reads the shields before its table, a shot is aimed
at the position before the position table, and the cockpit reads the weapon
slots at -1 when none is selected. The line-up and veer-away maneuvers,
Mkill_missile() and imperial_formation() steer by object -1;
push_mode() writes a fifth display mode past its four-deep stack;
init_intelligence_data() reads a raider's strike target past the nav table;
sprites at the screen's edge read past the row table; a turret's firing chance
reads the side of the previous turret's shot; Build_objective_list() and
cleanup_objectives() read the record after their eight; ships 8 and 9 keep
their projectile-evasion timers in the stress of ships 0 to 3; and
PollSceneHotspotInput() reads an event type it never set. In the original each
finds harmless data, or none that shows.

**How to reproduce:** nothing shows in play.

**How it was fixed:** by keeping each result without reaching outside the
table.

**Origin:** [wc2-re](https://github.com/neuromancer/wc2-re)
