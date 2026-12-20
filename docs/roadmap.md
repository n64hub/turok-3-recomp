# Roadmap: mouse in Botmatch

Goal: in Botmatch the mouse plays as it does in a PC shooter, as in PaxDino (wootbeer/paxdino, Turok: Rage Wars
recompiled). The mouse turns and looks 1:1, left click fires, wheel down picks the next weapon and wheel up the
previous one. Single player and controller split screen play as they do now.

Only the user accepts a milestone. A lot is done when its check has run in the game, not when it compiles.

| Milestone | Scope | State |
|---|---|---|
| M0 | Build from source, reproduce the bug, instrument the look | Done, awaiting acceptance ([report](reports/m0_setup.md)) |
| M1 | Diagnosis: why the mouse does nothing in Botmatch | Done, awaiting acceptance ([report](reports/m1_diagnosis.md)): H1; bot flag `+0x146C`, index `+0x06D4` |
| M2 | Mouse look in Botmatch | Done ([report](reports/m2_mouse_look.md)): L1, L4; L3 and the wheel in Botmatch played in M5; ladders in Botmatch not reached |
| M3 | Mouse wheel: next and previous weapon | Accepted 2026-12-20 ([report](reports/m3_mouse_wheel.md)): one change per notch with a physical mouse; W3 not needed |
| M4 | PC feel: sensitivity, invert, smoothness, buttons | F1-F3 done, F5 zoom confirmed by the user ([report](reports/m4_pc_feel.md)); F4 not traced |
| M5 | Regression, release notes, PR | R1, R2 done ([report](reports/m5_release.md)); R3 committed on `botmatch-mouse`, PR waits on the go-ahead |

## What we know (2026-12-19)

- The fork `vsmital/turok-3-recomp` is at upstream `n64hub/turok-3-recomp` `db8f411`, the same code as release
  v0.2.17. The ROM is the one that release stores in its data folder (`turok3.n64.us.z64`).
- Mouse look today ([lib/turok-engine/docs/mouse_look.md](../lib/turok-engine/docs/mouse_look.md)):
  `get_n64_input` in [src/main/main.cpp](../src/main/main.cpp) hands player 1's mouse deltas to
  `turok::add_mouse_motion` and makes the left button Z. A hook in the on-foot look `func_002CF978` (us.toml) calls
  `turok_spring_look`, which takes all pending motion and adds it to the yaw (`s2 + 0x6C`) and pitch (`s0 + 0xDD0`)
  of **whichever player struct the look is running for**. Ladders (`func_002D26F4`) and the weapon wheel
  (`func_002C4508`, `turok_wheel_pointer`) have their own hooks.
- The engine keeps one pending motion, one held pitch and one "last look" clock for the whole game
  ([lib/turok-engine/src/mouse_look.cpp](../lib/turok-engine/src/mouse_look.cpp), `take()`, `pitch_spring`). Nothing
  says which player the mouse belongs to.
- No mouse wheel handling exists. Weapons are on A (E, next) and B (Q, previous); holding either opens the wheel.
- PaxDino's approach (`src/main/fps_controls.cpp`): it finds the mouse's player by controller port
  (`player_on_port`), accumulates motion on SDL's event thread, writes that player's yaw and pitch once per game frame
  at the camera build, refuses to write when no match is live, and turns the wheel into short presses
  (`WheelPulse`: hold 2 reads, gap 2) of next/previous through the game's weapon wheel, with the wheel hidden for that
  pick so it doesn't flash.

## Working hypotheses for M1

| # | Hypothesis | How to tell |
|---|---|---|
| H1 | Bots are player structs run through the same `func_002CF978`. The first look of a frame takes the mouse's motion, often a bot's, and the shared held pitch is written into every player's pitch | Log each hook call: `s0`, `s2`, the struct's port or bot flag, dx/dy taken. Several calls per frame confirm |
| H2 | The human player in Botmatch looks through another function (multiplayer look, or a state other than on foot), so the hook never runs | No hook call while looking with the stick in Botmatch |
| H3 | The mouse never reaches the engine: `player_index != 0` for the keyboard once players are assigned, `game_input_disabled()`, or relative mouse mode not captured in the multiplayer screens | Log in `get_n64_input`: index, sensitivity, deltas |
| H4 | The wheel flag (player `+0x1354`) or another per-player state stays set in Botmatch, so the look returns early | Read `+0x1354` in the log |

**Outcome (M1):** H1. Every player, bots included, runs the look once a frame, player 1 last, and the first look
takes all the mouse. H2, H3 and H4 are ruled out ([M1 report](reports/m1_diagnosis.md)).

## M0 setup and reproduction

| Lot | Scope | Check |
|---|---|---|
| S1 | Submodules with `bash lib/turok-engine/tools/submodules.sh` (never `--recursive`), ROM copied to `roms/turok3.us.z64` (gitignored), `tools/recompile.sh`, CMake build on Windows | Our build boots to the title and plays the Breach with mouse look |
| S2 | Reproduce: Botmatch with 1-3 bots, keyboard and mouse as player 1, release v0.2.17 and our build | Written down: what the mouse does (nothing, turns a bot, jitters), whether left click fires |
| S3 | A Botmatch `--input` script (mouse columns) so a run needs nobody at the mouse; an env-var log in the look, ladder and wheel hooks and in `get_n64_input` | One scripted run produces the log for M1 |

## M1 diagnosis

| Lot | Scope | Check |
|---|---|---|
| D1 | Run the log in single player and in Botmatch; decide H1-H4 | Report with the log lines that decide it |
| D2 | Find how to tell the human's struct from a bot's: controller port in the player struct, a bot flag, or the order of the player array (Turok 2's controller structs 0x80131ED0 + 0x224 per port are a start; `syms/names.toml`) | One field, confirmed in single player, Botmatch with 1 and 3 bots, and 2-player split screen; added to `syms/names.toml` and CLAUDE.md's facts |

## M2 mouse look in Botmatch

| Lot | Scope | Check |
|---|---|---|
| L1 | The hooks pass the player's struct (`s0`) to the engine, which takes the mouse only for a human (`+0x146C == 0`) on the mouse's port (`+0x06D4`), first confirmed in single player; the engine keeps motion and springs per port and only applies the mouse to the port the keyboard and mouse play on (PaxDino's `mouse_port()` logic: port 0 unassigned, else the assigned player with the keyboard) | Botmatch: the mouse turns the human's view, no bot turns with it, bots' pitch is untouched |
| L2 | ~~If H2: hook the multiplayer look~~ Not needed: H2 ruled out in M1 | — |
| L3 | No writes outside a live match or to a freed player (PaxDino 0.1.5/0.1.6 crashes after quitting matches) | Quit and restart Botmatch 10 times; no crash, no stray turn on the next match |
| L4 | Ladders and the weapon wheel keyed the same way | Both work in Botmatch and single player |

The engine is shared with Turok 1 and 2 (`n64hub/turok-engine`): the change goes there first (a fork if upstream
isn't taking it), keeping the old single-player call working, then this repo's submodule moves to it.

## M3 mouse wheel weapons

| Lot | Scope | Check |
|---|---|---|
| W1 | Find what a short press of A and of B does in Turok 3 (next/previous weapon, or only opens the wheel) and whether the wheel shows | Noted in CLAUDE.md's facts |
| W2 | An SDL event watch counts wheel steps (flipped direction honoured); `get_n64_input` turns each step into a short press of A (wheel down, next) or B (wheel up, previous) with a gap, as PaxDino's `WheelPulse`, only on the mouse's port | Ten fast wheel steps change weapon ten times, in Botmatch and single player; none lost, none doubled |
| W3 | If short presses aren't enough: pick the slot directly through the wheel's struct (player `+0x1090`, `func_002C4508`), skipping empty slots | Same check, including with weapons missing from the ring |
| W4 | The wheel doesn't flash on screen for a wheel pick (PaxDino 0.1.1 fix) | Seen in a recording |
| W5 | Not while paused or in the menus (or, as in PaxDino, the wheel moves the menu cursor) | Wheel in the pause menu doesn't change weapon |

## M4 PC feel

| Lot | Scope | Check |
|---|---|---|
| F1 | Motion applied once per game frame from all events since the last one (PaxDino moved it from the controller read to the camera build to stop uneven turns); confirm Turok 3's `pending` path doesn't stutter at Framerate Display with interpolation | A slow constant pan shows no judder at 60 and 144 Hz |
| F2 | Raw, unaccelerated relative motion; cursor captured in Botmatch and released in menus and the overlay | Same counts give the same turn at any speed |
| F3 | Sensitivity curve like PaxDino's (0.5x at 1%, 3x at 100%, 50% default) and an Invert Mouse Y option on the General tab | Full slider usable; invert flips pitch only |
| F4 | Input lag: the frame order fix Turok 2 has ([input_lag.md](../lib/turok-engine/docs/input_lag.md)) checked for Turok 3; a 60 fps match option only if it doesn't change gameplay timing | Trace: camera moves in the first frame after the poll, or a reason it can't |
| F5 | Mouse buttons: right click and side buttons bound (proposal: right click = L, sniper zoom) | Agreed with the user, then tested |

## M5 release

| Lot | Scope | Check |
|---|---|---|
| R1 | Regression: single player (on foot, ladders, wheel), 2-4 player split screen with pads, Botmatch with keyboard and mouse plus pads; `tools/soak_plan.txt` round | All pass, no crash |
| R2 | File headers, `us.toml` comments, CLAUDE.md facts, README controls table (wheel), `releases/next.md` lines | Docs match the code |
| R3 | PR on `vsmital/turok-3-recomp` (and turok-engine), then a Windows build to play | A fresh build played in Botmatch from the README alone |

## Open questions

1. Right mouse button: L (sniper zoom), jump, or left unbound?
2. Should the fix be offered upstream to `n64hub/turok-3-recomp` and `n64hub/turok-engine`, or stay in the fork?
3. Botmatch with several mice is out of scope: one keyboard and mouse player, the others on pads.
