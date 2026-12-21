#ifndef __TUROK3_H__
#define __TUROK3_H__

#include <cstdint>
#include <string_view>

namespace t3 {
    inline constexpr std::u8string_view program_id = u8"Turok3Recompiled";
    inline constexpr std::string_view program_name = "Turok 3: Recompiled";

    // The game's code sections (register_overlays.cpp) and the patches over it (register_patches.cpp).
    void register_overlays();
    void register_patches();

    // The settings (config.cpp): RecompFrontend's tabs.
    void init_config();
    // Invert Mouse Y (config.cpp), read by the mouse's motion (src/main/mouse_motion.cpp) on SDL's event thread.
    bool get_invert_mouse_y();

    // Mouse look's movement from SDL's events, and the wheel's weapon changes (src/main/mouse_motion.cpp,
    // src/main/mouse_wheel.cpp).
    void mouse_motion_init();
    void mouse_wheel_init();
    // The A or B the wheel presses on this read of port 1 (src/main/main.cpp's get_n64_input), or 0.
    uint16_t mouse_wheel_buttons();

    // Maps the code at the TLB addresses it runs at, through the engine (register_overlays.cpp), before the game runs.
    void map_code_sections(uint8_t* rdram);
}

#endif
