// The mouse's movement for mouse look (docs/roadmap.md, M4), taken from SDL's motion events as they come instead of
// at the controller reads. The reads run on their own thread at the retrace, not in step with the game's frames
// (30 a second), so a frame's look took one read's movement, or two, or none: a slow pan turned unevenly. Here each
// event's movement goes to lib/turok-engine's pending motion at once (turok::add_mouse_motion), and the player's look
// takes all of it once a frame (us.toml's hook in func_002CF978), as PaxDino's fps_controls.cpp does. The scripted
// mouse of `--input` still enters at the reads (src/main/main.cpp).
//
// The movement is SDL's relative motion: in relative mode (the cursor held, while mouse look is on and the game has
// the input) SDL reads Windows' raw input, so it's the mouse's own counts, with no pointer acceleration. Outside it
// (the menus of RecompFrontend, Mouse Sensitivity at 0%) nothing is taken.
//
// Mouse Sensitivity (General) on PaxDino's curve: 50%, the default, turns as before (half a count's turn a count, see
// kRadiansPerCount in the engine), the bottom of the slider half as far and 100% three times as far, each step the same
// ratio, so the whole slider is usable (0% itself turns mouse look off); RecompFrontend's own scale is plain percent,
// where 100% only doubled the default. Invert Mouse Y (General, src/game/config.cpp) flips the look up and down only.
#include <cmath>

#ifdef _WIN32
#include "SDL.h"
#else
#include "SDL2/SDL.h"
#endif

#include "recompui/config.h"
#include "turok3.h"
#include "turok_engine.h"

namespace {
    // Counts handed to the engine for each of the mouse's at the default 50%, as RecompFrontend's scale gave them.
    constexpr float kAtDefault = 0.5f;
    constexpr float kLow = 2.0f;  // the default over 0%'s
    constexpr float kHigh = 3.0f; // 100%'s over the default

    float scale(float percent) {
        float range = percent < 50.0f ? kLow : kHigh;
        return kAtDefault * std::pow(range, (percent - 50.0f) / 50.0f);
    }

    int SDLCALL watch(void*, SDL_Event* event) {
        if (event->type != SDL_MOUSEMOTION || event->motion.which == SDL_TOUCH_MOUSEID || !SDL_GetRelativeMouseMode()) {
            return 0;
        }
        float percent = (float)recompui::config::general::get_mouse_sensitivity();
        if (percent <= 0.0f) {
            return 0;
        }
        float s = scale(percent);
        float dy = (float)event->motion.yrel * s;
        if (t3::get_invert_mouse_y()) {
            dy = -dy;
        }
        turok::add_mouse_motion((float)event->motion.xrel * s, dy);
        return 0;
    }
}

namespace t3 {
    void mouse_motion_init() {
        SDL_AddEventWatch(watch, nullptr);
    }
}
