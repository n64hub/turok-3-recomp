# M3: the mouse wheel changes weapon (2026-12-19)

## What a short press does (W1)

Played in Bloodlust with the keyboard. In Turok 3, a short tap of A (E) switches to the next weapon, and a short tap of
B (Q) to the previous one, with no weapon wheel shown. Holding either for about a second opens the wheel at the top of
the view. The D-pad tap tried first did nothing.

The three weapon-change functions show the same thing. `func_002C4740` and `func_002C4F90` read the controller's
buttons through the player's `+0xD38`: `0x8000` is A and `0x4000` is B.

So W3 (picking the slot through the wheel's struct) isn't needed. Short presses are enough, as in PaxDino.

## The change (W2, W4, W5)

- **`src/main/mouse_wheel.cpp`:**
  - An SDL event watch counts wheel steps, honouring a flipped wheel. At most 4 steps wait at once, so a long spin
    doesn't keep changing weapon after the wheel stops.
  - `t3::mouse_wheel_buttons()` turns each step into a 70 ms press: A for wheel down (next), B for wheel up
    (previous). A 70 ms gap follows each press. That is about two of the game's frames each, well short of the hold
    that opens the wheel.
- **`src/main/main.cpp`:** `get_n64_input` ORs those buttons into port 1, next to the mouse's left button (Z).
- **`src/game/mouse_player.cpp`:** `t3_mouse_player_active()` is true while the mouse player's look ran within the last
  200 ms. Steps count only then, and waiting steps are dropped otherwise. The look doesn't run in the menus, the pause
  menu or the scenes, so the wheel does nothing there. That keeps it from pressing A, which selects in the menus.

## Checks

Bloodlust with one bot, a real wheel through computer use (SDL wheel events, unlike its mouse moves):

| Action | Result |
|---|---|
| Two notches down on the title menu | Nothing: the cursor stays, nothing is selected |
| One notch down in the match | Pistol → blade; the wheel is not shown |
| One notch up | Blade → pistol |
| Two notches down in the pause menu | Nothing: the cursor stays on Resume |
| Three fast notches down | Ended on the pistol. With two weapons held, three steps would end on the blade, so a step may have been dropped, or a weapon without ammo skipped; this can't be told with two weapons |

## Played with a physical mouse

The user played with their own mouse and several weapons picked up: a quick spin of several notches changes weapon
once per notch. The three-notch result above was the two-weapon setup, not a lost step. W2's check holds.

## Not checked yet

- Single player.
