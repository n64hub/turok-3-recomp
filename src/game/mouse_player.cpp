// Whose look the mouse turns (docs/reports/m1_diagnosis.md). In a match every player, the bots too, runs the player's
// look (func_002CF978), its ladder look (func_002D26F4) and its weapon wheel (func_002C4508) once a frame, the bots
// first and player 1 last. lib/turok-engine's mouse look doesn't know whose look calls it: the first of the frame took
// all of the mouse's movement and its held pitch, so a bot turned with the mouse and player 1 never did. us.toml's hooks
// ask here first and call the engine only for the player the keyboard and mouse play: the one whose controller
// pointer (the player's +0xD38, the controller structs at 0x80131ED0 + 0x224 per port, which the wheel reads the
// stick through) is port 1's, the port src/main/main.cpp hands the mouse on. The bots read their own input buffer
// (0x80132990 in Botmatch and the attract demo), the other ports' players their own port's, and each looks as the game
// made it. t3_mouse_player_active says whether that player had control in the last 200 ms, for the mouse wheel's
// weapon picks (src/main/mouse_wheel.cpp).
#include <atomic>
#include <chrono>
#include <cstdint>

#include "recomp.h"

namespace {
    constexpr uint32_t kControllerPointer = 0xD38;
    constexpr uint32_t kControllers = 0x80131ED0;
    constexpr uint32_t kMousePort = 0;

    // When the keyboard and mouse player's look last asked, in steady-clock ticks: it has control while that's recent
    // (src/main/mouse_wheel.cpp).
    std::atomic<int64_t> last_seen{ 0 };
    constexpr auto kActive = std::chrono::milliseconds(200);
}

extern "C" int t3_mouse_player(uint8_t* rdram, uint32_t player) {
    bool mine = (uint32_t)MEM_W(kControllerPointer, (gpr)(int32_t)player) == kControllers + kMousePort * 0x224;
    if (mine) {
        last_seen.store(std::chrono::steady_clock::now().time_since_epoch().count(), std::memory_order_relaxed);
    }
    return mine;
}

extern "C" int t3_mouse_player_active(void) {
    auto seen = std::chrono::steady_clock::time_point(
        std::chrono::steady_clock::duration(last_seen.load(std::memory_order_relaxed)));
    return std::chrono::steady_clock::now() - seen < kActive;
}
