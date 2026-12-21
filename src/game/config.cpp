// The settings: RecompFrontend's General, Controls, Graphics, Sound and Mods tabs, with a first-person shooter's default
// bindings. Its own Graphics options carry what a recomp needs: Resolution and MS Anti-Aliasing (high resolution),
// Framerate (interpolation to the display's rate) and Aspect Ratio and HUD Placement (widescreen). General adds Look
// Spring (lib/turok-engine) and Invert Mouse Y.

#include <atomic>
#include <filesystem>
#include <fstream>

#include "recompinput/input_mapping.h"
#include "recompinput/input_types.h"
#include "recompui/config.h"
#include "util/file.h"
#include "turok3.h"
#include "turok_engine.h"

// The game walks and strafes on the C buttons and turns and looks with the control stick; Z fires, R jumps, A and B
// change weapon (a tap; a hold opens the weapon wheel) and D-pad Right toggles sniper mode on a weapon with a scope
// (func_002C5FA8). L does nothing in a match (the layout copies the pad as it is, func_00250B00, and only a counter,
// func_002CCAA4, reads L), and the game has no map, unlike Turok 1 and 2, where L shows one. Here that is the layout a shooter has today: walking on the left stick (and WASD), looking on
// the right stick (and the arrow keys, and the mouse: src/main/mouse_motion.cpp), firing on the right trigger (and the
// left mouse button), jumping on the bottom face button (and Space), the weapons on the shoulder buttons (and Q and E,
// and the mouse wheel) and sniper mode on the top face button (and Tab, and the right mouse button), all D-pad Right.
// The game looks down with the stick pushed up, as a plane's stick, so the up arrow and the right stick pushed up push
// the game's stick down: up looks up.
static void set_default_bindings() {
    using recompinput::GameInput;
    using recompinput::InputField;
    auto key = [](GameInput input, std::initializer_list<SDL_Scancode> keys) {
        std::vector<InputField> fields;
        for (SDL_Scancode k : keys) {
            fields.push_back(InputField::keyboard(k));
        }
        recompinput::set_default_mapping_for_keyboard(input, fields);
    };
    key(GameInput::C_UP, { SDL_SCANCODE_W });
    key(GameInput::C_DOWN, { SDL_SCANCODE_S });
    key(GameInput::C_LEFT, { SDL_SCANCODE_A });
    key(GameInput::C_RIGHT, { SDL_SCANCODE_D });
    key(GameInput::X_AXIS_NEG, { SDL_SCANCODE_LEFT });
    key(GameInput::X_AXIS_POS, { SDL_SCANCODE_RIGHT });
    key(GameInput::Y_AXIS_NEG, { SDL_SCANCODE_UP });
    key(GameInput::Y_AXIS_POS, { SDL_SCANCODE_DOWN });
    key(GameInput::Z, { SDL_SCANCODE_LCTRL });
    key(GameInput::R, { SDL_SCANCODE_SPACE });
    key(GameInput::A, { SDL_SCANCODE_E });
    key(GameInput::B, { SDL_SCANCODE_Q });
    key(GameInput::START, { SDL_SCANCODE_RETURN });
    key(GameInput::DPAD_LEFT, { SDL_SCANCODE_J });
    key(GameInput::DPAD_RIGHT, { SDL_SCANCODE_L, SDL_SCANCODE_TAB });
    // L does nothing in a match: left unbound, as RecompFrontend's default would put it
    // on E, which changes weapon.
    key(GameInput::L, {});
    key(GameInput::DPAD_UP, { SDL_SCANCODE_I });
    key(GameInput::DPAD_DOWN, { SDL_SCANCODE_K });

    auto pad = [](GameInput input, std::initializer_list<InputField> fields) {
        recompinput::set_default_mapping_for_controller(input, fields);
    };
    pad(GameInput::C_UP, { InputField::controller_analog(SDL_CONTROLLER_AXIS_LEFTY, false) });
    pad(GameInput::C_DOWN, { InputField::controller_analog(SDL_CONTROLLER_AXIS_LEFTY, true) });
    pad(GameInput::C_LEFT, { InputField::controller_analog(SDL_CONTROLLER_AXIS_LEFTX, false) });
    pad(GameInput::C_RIGHT, { InputField::controller_analog(SDL_CONTROLLER_AXIS_LEFTX, true) });
    pad(GameInput::X_AXIS_NEG, { InputField::controller_analog(SDL_CONTROLLER_AXIS_RIGHTX, false) });
    pad(GameInput::X_AXIS_POS, { InputField::controller_analog(SDL_CONTROLLER_AXIS_RIGHTX, true) });
    pad(GameInput::Y_AXIS_NEG, { InputField::controller_analog(SDL_CONTROLLER_AXIS_RIGHTY, false) });
    pad(GameInput::Y_AXIS_POS, { InputField::controller_analog(SDL_CONTROLLER_AXIS_RIGHTY, true) });
    pad(GameInput::Z, { InputField::controller_analog(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, true) });
    pad(GameInput::R, { InputField::controller_digital(recompinput::SDL_CONTROLLER_BUTTON_SOUTH),
        InputField::controller_analog(SDL_CONTROLLER_AXIS_TRIGGERLEFT, true) });
    pad(GameInput::A, { InputField::controller_digital(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) });
    pad(GameInput::B, { InputField::controller_digital(SDL_CONTROLLER_BUTTON_LEFTSHOULDER) });
    pad(GameInput::DPAD_RIGHT, { InputField::controller_digital(SDL_CONTROLLER_BUTTON_DPAD_RIGHT),
        InputField::controller_digital(recompinput::SDL_CONTROLLER_BUTTON_NORTH) });
    // Not on the left shoulder, RecompFrontend's default, which is B here.
    pad(GameInput::L, {});
    pad(GameInput::START, { InputField::controller_digital(SDL_CONTROLLER_BUTTON_START) });
}

namespace {
    const std::string invert_mouse_y_option = "invert_mouse_y";
    // Read from the config at each change, so SDL's event thread reads a bool at each of the mouse's movements.
    std::atomic<bool> invert_mouse_y{ false };
}

bool t3::get_invert_mouse_y() {
    return invert_mouse_y.load(std::memory_order_relaxed);
}

void t3::init_config() {
    set_default_bindings();

    std::filesystem::path app_dir = recompui::file::get_app_folder_path();
    if (!app_dir.empty()) {
        std::filesystem::create_directories(app_dir);
        // Mouse look on from the first start: RecompFrontend's Mouse Sensitivity defaults to 0, which turns it off (its
        // default is for gyro mapped to the mouse). Where the General settings were never saved, they start with it at
        // 50%; every other option is left out of the file and so at its default. A page reads its saved files in before
        // this runs, so a player's own setting is never overwritten.
        std::filesystem::path general = app_dir / "general.json";
        if (!std::filesystem::exists(general)) {
            std::ofstream(general) << "{ \"mouse_sensitivity\": 50 }\n";
        }
    }

    recompui::config::GeneralTabOptions general_options{};
    general_options.has_rumble_strength = true;
    general_options.has_gyro_sensitivity = true;
    general_options.has_mouse_sensitivity = true;
    recomp::config::Config& general = recompui::config::create_general_tab(general_options);
    // Look Spring (lib/turok-engine's docs/mouse_look.md): Original gives back the stick's own look up and down, which
    // springs back level, in place of the engine's held one.
    turok::add_look_spring_option(general);
    // Invert Mouse Y (src/main/mouse_motion.cpp): the mouse moved forward looks down. The stick and the arrow keys are
    // left as they are.
    general.add_bool_option(
        invert_mouse_y_option,
        "Invert Mouse Y",
        "Moving the mouse forward looks down instead of up. The control stick and the arrow keys are not changed.",
        false);
    // Called on load too, with the saved value, and at each change.
    general.add_option_change_callback(invert_mouse_y_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
           recomp::config::OptionChangeContext) {
            if (const bool* value = std::get_if<bool>(&cur_value)) {
                invert_mouse_y.store(*value);
            }
        });
    recompui::config::create_controls_tab();
    // RT64 copies no frame into RDRAM: the game never reads a frame it drew, nor writes into one (lib/turok-engine's
    // docs/render_to_ram.md). Its Copy Frames to RAM option turns the copy back on.
    turok::add_copy_frames_option(recompui::config::create_graphics_tab());
    recompui::config::create_sound_tab();
    recompui::config::create_mods_tab();
    recompui::config::finalize();
}
