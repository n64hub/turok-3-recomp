# M4: the PC mouse feel (2026-12-20)

## The changes

- **F1, even turns:** `src/main/mouse_motion.cpp`.
  - An SDL event watch hands each motion event's movement to the engine as it comes (`turok::add_mouse_motion`). The
    player's look takes all of it once a game frame.
  - Before, the movement went in at the controller reads (`src/main/main.cpp`'s `get_n64_input`). Those run on their
    own thread at the retrace, not in step with the game's 30 frames a second, so a frame could take one read's
    movement, two, or none. PaxDino fixed the same thing.
  - The `--input` script's mouse columns still enter at the reads.
- **F2, raw motion:** the motion is SDL's relative motion, taken only in relative mode (the cursor held while mouse look
  is on and the game has the input). There SDL reads Windows' raw input: the mouse's own counts, with no pointer
  acceleration. Nothing of SDL's defaults was changed for this.
- **F3, sensitivity:** PaxDino's curve.
  - 50% (the default) turns as before: 0.06° a count.
  - 0% turns half as far and 100% three times as far, each step the same ratio.
  - Before, RecompFrontend's plain percent made 100% only twice the default and the bottom of the slider too slow to
    use. 0% still turns mouse look off and frees the cursor, as RecompFrontend does.
- **F3, Invert Mouse Y:** a new switch on the General tab, `src/game/config.cpp`, below Look Spring. It flips the
  mouse's look up and down only, not the stick or the arrow keys.

## Checks

Bloodlust with one bot. Steady relative mouse movement was sent through Windows' `mouse_event`, which reaches raw
input unlike computer use's pointer moves. Each turn was read from the look log (`T3_LOOK_LOG`).

| Test | Expected | Measured |
|---|---|---|
| Pan right: 5 counts every 4 ms for 3 s (3750 counts), 50% | 3.927 rad, every count | 3.927 rad over 90 frames |
| Per frame of that pan | about 8.3 moves a frame | 8 moves (0.042 rad) on most frames; 7 or 11 on a few, from the sender script's timer, not the game |
| Pan up 375 counts, invert off | +0.393 rad pitch, looks up | +0.393, looks up |
| The same, invert on | −0.393 rad | −0.393 (a first try was cut short when the bot killed the player) |
| 620 counts right at 98% | 620 × 0.5 × 3^(48/50) × 0.06° = 1.864 rad | 1.864 rad |

The new option shows on the General tab, with its description, and switches while the game runs.

## Not done in M4

- **F4, input lag:** not traced. Motion now reaches the look as soon as SDL has the event, so the only delay the mouse
  adds is the time to the next game frame. The lot's frame-order trace and a 60 fps match are still open.
- **F5, the right mouse button:** you chose sniper zoom. The first build pressed L, as the repo's controls said Tab
  does, and you couldn't zoom with it. The game zooms on D-pad Right instead:
  - `func_002C5FA8` toggles sniper mode on a press of D-pad Right (0x100, pressed and held, in the player's buttons
    at +0xD4C/+0xD50). It turns it off with a sound when it's on (+0xF4C). Otherwise it turns it on when the weapon
    has a scope: weapons 6, 7, 10 and 13 of the table at 0x8010BAC8 (+0xBBC the weapon, its +0x14 nonzero).
  - The default layout copies the pad as it is (`func_00250B00`): the other layout's table at 0x801031E0 swaps L
    and R and the D-pad with the C buttons, but it isn't used. Nothing in a match reads L but a counter
    (`func_002CCAA4`).
  - So the right button now presses D-pad Right. It builds; it isn't played yet, because Botmatch starts with no
    scoped weapon. Side buttons are left unbound.
  - Tab was bound to L in `src/game/config.cpp` as "sniper mode" and didn't zoom either. Its default is now D-pad
    Right, beside the L key. Saved keyboard bindings keep what they had, so an existing install still has Tab on L
    until its bindings are reset. The controller's top face button, L before, is D-pad Right too.
- **Smoothness at a physical mouse and at 144 Hz with Framerate interpolation:** for you to judge. The numbers above
  show even turns at the game's frame rate.
