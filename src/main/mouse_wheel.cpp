// The mouse wheel changes weapon: wheel down the next weapon, wheel up the previous one, as a
// PC shooter does. The game changes weapon on a short press of A (the next) and of B (the previous), its manual's
// controls page; held, either opens the weapon wheel instead (us.toml, func_002C3E44), so each wheel step becomes a
// press short enough not to open it, with a gap before the next so the game sees each press apart. RecompFrontend
// binds no mouse wheel, so it's fixed here, on port 1 alongside the mouse's look and left button
// (src/main/main.cpp's get_n64_input).
//
// Steps only count while the game holds the cursor (SDL's relative mode, as for the motion: not over RecompFrontend's
// menus) and the keyboard and mouse player has control: its look ran within the last 200 ms
// (t3_mouse_player_active, src/game/mouse_player.cpp). In the menus, the pause menu and the scenes the look doesn't
// run, so the wheel there neither presses A, which selects, nor queues picks for later. At most four steps wait at
// once, so a long spin doesn't keep changing weapon after the wheel stops.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>

#ifdef _WIN32
#include "SDL.h"
#else
#include "SDL2/SDL.h"
#endif

#include "turok3.h"

extern "C" int t3_mouse_player_active(void);

namespace {
    using Clock = std::chrono::steady_clock;

    constexpr uint16_t kButtonA = 0x8000; // the next weapon
    constexpr uint16_t kButtonB = 0x4000; // the previous weapon
    constexpr int kMaxQueued = 4;
    // A press of two of the game's frames (30 a second), well short of the hold that opens the wheel, and as long
    // a gap.
    constexpr auto kPress = std::chrono::milliseconds(70);
    constexpr auto kGap = std::chrono::milliseconds(70);

    // Steps not yet pressed: below 0 the next weapon (wheel down), above 0 the previous (wheel up). Written on the
    // event thread, read on the input thread.
    std::atomic<int> queued{ 0 };

    // The press under way, the input thread's alone.
    uint16_t pressing = 0;
    Clock::time_point press_end{};
    Clock::time_point gap_end{};

    int SDLCALL watch(void*, SDL_Event* event) {
        if (event->type == SDL_MOUSEWHEEL) {
            int y = event->wheel.y;
            if (event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED) {
                y = -y;
            }
            if (y != 0 && SDL_GetRelativeMouseMode() && t3_mouse_player_active()) {
                int now = queued.load();
                int next;
                do {
                    next = std::clamp(now + y, -kMaxQueued, kMaxQueued);
                } while (!queued.compare_exchange_weak(now, next));
            }
        }
        return 0;
    }
}

namespace t3 {
    void mouse_wheel_init() {
        SDL_AddEventWatch(watch, nullptr);
    }

    // The buttons the wheel presses on this read of port 1.
    uint16_t mouse_wheel_buttons() {
        Clock::time_point now = Clock::now();
        if (pressing != 0) {
            if (now < press_end) {
                return pressing;
            }
            pressing = 0;
            gap_end = now + kGap;
        }
        if (now < gap_end) {
            return 0;
        }
        if (!t3_mouse_player_active()) {
            queued.store(0);
            return 0;
        }
        int steps = queued.load();
        if (steps == 0) {
            return 0;
        }
        int step = steps < 0 ? -1 : 1;
        queued.fetch_sub(step);
        pressing = step < 0 ? kButtonA : kButtonB;
        press_end = now + kPress;
        return pressing;
    }
}
