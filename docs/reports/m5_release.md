# M5: regression and release (2026-12-20)

## R2: the code and the docs

- **Development logging removed:**
  - `src/game/look_log.cpp`;
  - its four hooks in `us.toml` (the look's entry, before and after the look, the ladder);
  - its calls in `src/main/main.cpp`.

  The game was recompiled from `us.toml` and built clean.
- **Declarations moved:** the wheel's and the mouse motion's are in `include/turok3.h` beside `get_invert_mouse_y`.
- **Headers:** the header comments of `src/main/main.cpp`, `src/game/config.cpp`, `src/main/mouse_motion.cpp`,
  `src/main/mouse_wheel.cpp` and `src/game/mouse_player.cpp` say what each does now.
- **README controls:**
  - the mouse wheel changes weapon;
  - the right mouse button and Tab zoom;
  - why L isn't the zoom;
  - the sensitivity curve and Invert Mouse Y.
- **CLAUDE.md:** its keyboard and mouse fact is rewritten, and the match fact (whose look the mouse turns) was added in
  M2.
- **`releases/next.md`:** four lines for players:
  - mouse look in Botmatch;
  - the wheel;
  - the smoother look, the sensitivity curve and Invert Mouse Y;
  - the zoom on the right button, Tab and the top face button.
- **`tools/ci/check_repo.py`:** passes.

## R1: regression play of the clean build

Driven with the keyboard. Steady mouse movement was sent through Windows' `mouse_event`, which reaches raw input.

| Scene | Checked | Result |
|---|---|---|
| Launcher | starts, Start Game | pass |
| Intros, title, attract demo (two bots, split screen) | runs on its own; a 2 s mouse pan during it | pass, the demo plays on |
| Character screen | wheel scrolled | nothing happens: pass |
| Single player, the Breach | mouse pan turns the view; one wheel notch | turns; blade → Bow: pass |
| Bloodlust, first match | mouse pan; one wheel notch | turns; pistol → blade: pass |
| Pause, Quit, Yes, results, Begin Match | quit and start again (L3) | pass |
| Bloodlust, second match | mouse pan; one wheel notch | turns; pistol → blade: pass |

Played by the user during M3 and M4 with a physical mouse:
- the wheel, one weapon per notch on a fast spin;
- the sniper zoom on the right button.

## Not covered

- **Split screen with 2-4 controllers:** no pads here. By design players 2-4 keep the game's own look up and down
  (M2 report).
- **Ladders in Botmatch:** none reached in play. The hooks are gated the same way as the look on foot.
- **The soak plan's Linux round (`tools/soak_plan.txt`):** it needs Docker and the Linux build.
- **F4:** the input-lag trace from M4.

## R3

The work is committed on the branch `botmatch-mouse`. The push to `vsmital/turok-3-recomp` and the PR wait for the
user's go-ahead. `CLAUDE.md` says every fix is released once it merges (`tools/release.sh`).
