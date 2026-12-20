# CLAUDE.md

A static recompilation of the N64 *Turok 3: Shadow of Oblivion* (USA) with N64Recomp, N64ModernRuntime, RecompFrontend
and RT64. No decompilation exists: the functions are found in the ROM. Almost all of it is written by AI agents, so
this file is what the next one needs: the rules, where things are, and the facts about the game the code can't say on
its own.

## What lives where

This repo is the game: its symbols, its recompilation, the patches over it and the desktop build. What the Turok games
share is `lib/turok-engine` (n64hub/turok-engine, its README says what is there and how a game uses it): change it
there, then move this repo's submodule onto the commit.

- `syms/layout.toml`: where the game's code is in the ROM and where it runs (through the TLB, at 0x00200400 and
  0x00400000). `syms/names.toml`: the names known, kept for good, and the engine's natives (`turok_*`).
  `syms/turok3.us.syms.toml`: written from both and the ROM by `lib/turok-engine/tools/gen_syms.py`, never by hand.
- `us.toml`: N64Recomp's configuration, with the functions the engine replaces (`ignored`) and the hooks;
  `tools/recompile.sh` writes `RecompiledFuncs/` with it, and the audio microcode with `aspMain.us.toml`.
- `patches/` and `patches.toml`: MIPS C recompiled into PatchesLib. `ui_funcs.h`, `patch_helpers.h` and
  `recompui_event_structs.h` are RecompFrontend's.
- `src/main/main.cpp`: RecompFrontend's main with the GameEntry, which calls the engine at init, at each thread's
  creation and from the audio callbacks. `src/game/`: the settings and the natives the patches call.
- `lib/`: `turok-engine`, upstream `rt64`, `N64ModernRuntime` and `RecompFrontend` at the commits N64Recomp-browser's
  web forks are built on, and `N64Recomp-browser`, whose `patches/` `tools/build_n64recomp.sh` and `CMakeLists.txt`
  apply to the other three. `runtime-patches/` are this game's own over them.
  A checkout gets them with turok-engine's `tools/submodules.sh`, from a cache its checkouts on the machine share:
  `bash lib/turok-engine/tools/submodules.sh` after `git submodule update --init lib/turok-engine` (at a pin that has
  it), or that script from any turok-engine checkout, given this one's path. Never `git submodule update --init
  --recursive`: it downloads them all again, about 20 minutes, most of it rt64's `contrib/dxc`.
- `tools/build_web.sh` and `tools/docker/Dockerfile.web`: the web page (`docs/web.md`), built with Emscripten in
  N64Recomp-browser's image. `RECOMP_KUSEG_WINDOW` (CMakeLists.txt) gives the TLB-mapped code its memory on the web.
- `tools/release.sh` and `tools/docker/Dockerfile.linux`: the desktop releases for Windows and Linux (the script's header
  says how). Each change a player would notice adds a line to `releases/next.md`; a release moves it to
  `releases/v<version>.md`. Every fix is released: the work that lands one cuts the release once it merges, unasked,
  or waits for one already in flight, which carries it.
- `tools/soak_plan.txt`: one round through the game's scenes for the desktop soak, a play of the Linux build by it
  that fails on a crash, an exit or a picture standing still (its header says what the round plays and for how long).
- `icons/`: drawn by `tools/icon.ps1` from plain text and shapes.
- Comments beside the code, for how and why: each file's header. Read the header of the file you change and update
  it in the same commit.

## Rules

- No ROMs, ROM-derived assets or extracted game data in git, CI or PRs (`tools/ci/check_repo.py` checks). Only the
  names, addresses and sizes in `syms/` and the layout file. The ROM is `roms/turok3.us.z64`, never committed.
- CI builds everything but the ROM-generated sources, without linking, on Windows and Linux. turok-engine's CI calls
  it with `engine-ref` to build this repo's `main` against an engine commit.

## Facts about the game

Turok 3 runs Turok 2's engine with its renderer rewritten, so most of Turok 2's facts hold with other addresses
(`syms/names.toml` has Turok 2's names, found here by their code). Where it differs:

- The program is longer than the MB the console's boot code copies: t3_boot_main copies the next 512 KB (ROM 0x101000
  on) to 0x80100400 itself, word by word from the cartridge bus. The runtime can't read the bus, so
  `t3::map_code_sections` makes that copy before the game runs and us.toml jumps over the loop. The code and data run
  to 0x80114B60 (0x00314B60 through the TLB); bss follows.
- The second block is the ROM straight after the program (0x115760, 0x4DF50 bytes), which t3_VmInit copies into the top
  MB of an 8 MB console and maps at 0x00400000 with 1 MB pages. The VM server hands out regions from 0x00800000:
  the first one's pointers into itself (an audio bank's) are linked there. Its data is in main's but for a few tables
  between its functions, and its functions sit end to end otherwise, so the layout calls it packed: gen_syms then
  takes a few words of code between two functions as a start, and the game reaches some of them only through pointers.
- Files are RNC-packed (method 1 or 2), and the unpacker is hand-written assembly entered at the delay slot of its
  wrapper's `jr $ra`: a split there leaves every packed file as it was read, and the game crashes walking garbage.
- Some small game functions have the shape of libultra's debug monitor (`__rmonHitCpuFault` and its two callees), and
  n64sym names them so. N64Recomp then leaves them to the runtime, so `syms/names.toml` names them `t3_Records*`. A
  "Failed to find function" at an address the syms have is a function under a name the runtime replaces.
- The rest is Turok 2's: the FPU in FR mode (`turok::set_fpu_mode`), the VM server (`turok_vm_map_rom_region`), the
  DMA thread (`turok_pi_raw_start_dma`, OS_EVENT_PI with message 0x7D1), the audio pace (`turok_ai_get_status`), the
  default VI mode the game waits on (osViModeNtscLpn1 at 0x8010BEC0), osClockRate (0x80171B40), a Controller Pak in
  port 1 and osMotorInit for the Rumble Pak (`turok_motor_init`), and aspMain, byte for byte Turok 2's. Its pak has
  3 banks (`turok::controller_pak_banks<3>`), not Turok 2's 12: a save takes 16 pages, not 90.
- Its rumble code is Turok 2's: func_00251DD8 probes, from four callers that walk the controller structs (0x80131ED0 +
  0x224 per port), with the struct's OSPfs at +0xD8, and sets the Rumble Pak's flag at +0xC8; func_00251C94 drives the
  motor each frame. The save screens (func_004045C8, func_004051F0, func_00405998) probe with their own OSPfs, in a
  table at 0x80177250. `turok::set_rumble_pfs` in `on_init` gives the first a Rumble Pak in port 1, so the controller
  rumbles, and the second still finds the Controller Pak.
- Widescreen (lib/turok-engine's `docs/widescreen.md`) hooks Turok 2's places, found by their code, each with a comment
  in `us.toml`: the frame (func_00285424) starts its display list, whose head is the pointer at 0x80138230, and ends it;
  the HUD's rectangles are func_0028D318's, but for its messages (func_00214C3C, func_00214FC0), its weapon wheel
  (func_002C3E44) and its bosses' health bars (func_0020B530), closed out of it; the camera (func_0028EA30) keeps its
  view-projection matrix as floats at +0x1E0 of its struct, which the culling reads. One is Turok 3's own
  (`src/game/widescreen.cpp`): the boot screens, the title and the menus are func_00414FD0's, in the second block, which
  draws their swirling backdrop as a 3D mesh that covers no more than 16:9 and converts its float matrix at 0x00415634,
  where a wider window widens it.
- The keyboard and mouse are Turok 2's: `src/game/config.cpp` binds a shooter's layout to the game's C buttons
  (walking), stick (looking), Z (fire) and R (jump). `src/main/mouse_motion.cpp` hands the mouse's movement, from SDL's
  events, on PaxDino's sensitivity curve and with Invert Mouse Y, to the engine's mouse look, which us.toml's hook in
  the player's look (func_002CF978) adds to the yaw and pitch. `src/main/main.cpp` makes the left button Z and the
  right D-pad Right, and `src/main/mouse_wheel.cpp` makes each wheel step a short press of A (down, the next weapon) or
  B (up, the previous): a tap of either changes weapon, and only a hold opens the weapon wheel. The sniper zoom is
  D-pad Right (func_002C5FA8 toggles it on a weapon with a scope), not L, which nothing in a match reads; Tab and the
  controller's top face button press it too. `--input <file>` plays a scripted controller for tests (its comment says
  the format). The game looks down with the stick pushed up, as a plane's stick (seen on the page: the up arrow held
  looked at the floor), so the up arrow and the right stick push the stick down: up looks up. The menus read the stick
  too, as direction bits, which us.toml swaps back so that up moves their cursor up.
- In a match every player, the bots too, runs the player's look (func_002CF978), its ladder look and its weapon
  wheel, once a frame, the bots first and player 1 last; players are 0x15F8 apart, struct and object one address. The
  mouse look's hooks call the engine only for `t3_mouse_player` (`src/game/mouse_player.cpp`): the player whose
  controller pointer, +0xD38, is port 1's controller struct (0x80131ED0). Bots read their own (0x80132990); +0x146C is
  1 for a bot, +0x06D4 the player's place in the list (`docs/reports/m1_diagnosis.md`).
- The VI mode the game builds for itself (func_00406364) puts field 0's origin at the framebuffer's start, where
  libultra's modes put it one row in. RT64 finds the framebuffer at that origin on N64Recomp-browser v0.186.0 and later
  (its `docs/forks.md`, rt64 f5afe59); before that the desktop build showed the VI's RAM at 1x, never wider than 4:3.
- Smooth motion is RT64's own (Framerate): it interpolates once it finds the framebuffer the VI shows among those the
  game drew.
- The finder's mistakes show up as a stack that doesn't balance: a function split in two leaves $sp short after the
  call, and a crash far from it. Thread entries that never return are the only functions that should be unbalanced
  (the VM server and pager, the DMA, VI and PI managers' threads), and the exception code, which never runs.
