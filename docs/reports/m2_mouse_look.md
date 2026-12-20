# M2: mouse look in Botmatch (2026-12-19)

## The change

`src/game/mouse_player.cpp`: `t3_mouse_player(rdram, player)` is true for the player whose controller pointer
(`+0xD38`) is port 1's controller struct (`0x80131ED0`), the port `src/main/main.cpp` hands the mouse on. The hooks
in `us.toml` call the engine only for that player:

| Hook | Player | Engine call kept for that player only |
|---|---|---|
| `func_002CF978` (on foot) | `s0` | `turok_spring_look` |
| `func_002D26F4` (ladder, both) | `s0` | `turok_spring_turn`, `turok_spring_pitch` |
| `func_002C4508` (weapon wheel) | callers' `s2` (`a0` on entry) | `turok_wheel_pointer`; the stick's up/down swap stays for all |

`lib/turok-engine` is unchanged. Every other look, the bots' in a match and the attract demo's, runs as the game
made it.

Why `+0xD38` rather than the bot flag (`+0x146C`) and index (`+0x06D4`) M1 found: it is the link the game itself
uses (the wheel reads the stick through it), and its values were checked in all three settings:

| Snapshot | Struct | `+0xD38` |
|---|---|---|
| Single player, the Breach | `8068F0E0` (Danielle) | `80131ED0` (port 1) |
| Botmatch | `8068CE00` (Danielle) | `80131ED0` (port 1) |
| Botmatch | `8068E3F8` (bot) | `80132990` |
| Attract demo | `8068ED60`, `80690358` (bots) | `80132990` |

## Checks

`--input` script: the mouse 5 counts right each read, no buttons (`out/m2bm/mouse_right.txt`). Menus driven with
the keyboard.

| Run | Struct | Looks | Yaw turned by the hook | Pitch moved by the hook |
|---|---|---|---|---|
| Attract demo | `80690358`, `8068ED60` (bots) | 4374 | 0 | 0 |
| Bloodlust, one bot | `806894B0` (Danielle) | 460 | 460, 4.82 rad (460 × 5 counts) | 0 |
| Bloodlust, one bot | `8068AAA8` (bot) | 277 | 0 | 0 |
| Single player, the Breach | `8068F470` (Danielle) | 361 | 361, 3.79 rad | — |

On screen, the Botmatch view and the Breach view turned steadily right with no key held. Before the fix
(M0, M1) the same script turned the first bot of each frame and never player 1.

## Not checked yet

- A physical mouse: computer use's absolute moves barely reach SDL's relative mode, so all turning here is the
  `--input` script's, which enters at the same `turok::add_mouse_motion` as the mouse.
- Ladders and the weapon wheel in Botmatch (same test, not played).
- Split screen with pads: players 2-4 now get the game's own look up and down (it eases and springs back), since the
  engine's held pitch is player 1's alone. Before, all of them shared one held pitch with player 1 and the bots. A
  held look per port would need the engine to keep a spring per player (roadmap F-lots or an engine change).
- Quit and restart a Botmatch several times (L3). The fix writes nothing of its own: it only decides whether the
  engine's existing call runs.
