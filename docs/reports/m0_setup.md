# M0: build from source, logging, first evidence (2026-12-19)

## Build on Windows without WSL (S1)

| Piece | Where | Note |
|---|---|---|
| Submodules | `bash lib/turok-engine/tools/submodules.sh` | 362 s the first time; cache in `~/.cache/turok-git` |
| ROM | `roms/turok3.us.z64` | Copy of the ROM the release stores in its data folder (`turok3.n64.us.z64`) |
| clang-cl, ld.lld | `<tools>\llvm22` | LLVM 22.1.8 win64 (`bin`, `lib\clang`), as upstream CI. **No MIPS backend** |
| MIPS clang, ld.lld | `<tools>\zig` | Zig 0.14.1: `zig clang -target mips`, `zig ld.lld` |
| make | `<tools>\bin\make.exe` | A small stand-in, not in this repo: runs the Makefile's compile and link of `patches/` |

```sh
export PATH="<tools>/llvm22/bin:<tools>/bin:$PATH"
bash tools/recompile.sh -G Ninja -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_C_COMPILER=clang-cl \
      -DCMAKE_CXX_COMPILER=clang-cl -DPATCHES_C_COMPILER=<tools>/zig/zig.exe -DPATCHES_LD=<tools>/zig/zig.exe
ninja -C build Turok3Recompiled
```

4341 functions recompiled. Runs from the repo root with `portable.txt` and a copy of the stored ROM there (both
gitignored), so the player's own settings and saves are not touched. `--boot --window 1280x960` reaches the title and
its attract demo.

## Logging (S3)

`src/game/look_log.cpp`, on with `T3_LOOK_LOG=<file>`: the look's start (`func_002CF978` entry hook, new in
`us.toml`), before and after `turok_spring_look`, the ladder hook, and each port's input read in `get_n64_input`.

## First evidence: the attract demo (H1)

The title's attract demo is a two-view bot match. With `--input` moving the mouse 5 counts right each read
(no buttons), 75 s:

| Struct (= object) | Look calls | Yaw turned by the hook | Pitch moved by the hook |
|---|---|---|---|
| `80690358` (looks first each frame) | 428 | 428 calls, 4.48 rad | 174 calls |
| `8068ED60` (looks second) | 434 | 1 call | 67 calls |

- Both demo players, which are bots, run `func_002CF978` once a frame, always in the same order.
- The engine's `take()` gives all pending motion to the first look of the frame (0.0105 rad = 5 counts × 0.12°).
  The second gets none.
- The one held pitch is shared, so it moves the other player's pitch as well.
- In a match the struct and the object are the same address (`s0 == s2`, `a0 == a1` at the entry).

So the mouse turns whichever player looks first, not the keyboard and mouse player. The played Botmatch below
shows the human does not run this look at all.

## Run it

```sh
T3_LOOK_LOG=look.log ./build/Turok3Recompiled.exe --window 1280x960
```

## A played Botmatch (S2), 2026-12-19

Bloodlust, Danielle on keyboard and mouse, three bots, driven by Claude with computer use. Log: `look_botmatch.log`
in the repo root (gitignored).

- On screen: the mouse turned nothing; the left button fired (ammo 20 to 17); the right arrow turned the view.
- Input reads in the match: `p=0 taken=1 sens=50 disabled=0 rel=1`. The mouse is handed to the engine as in single
  player, so **H3 is ruled out**. (The synthetic absolute moves of computer use barely reach SDL's relative mode:
  2 reads of 0.5 counts, both during the countdown, before any look ran. Real mouse turning must be checked with a
  physical mouse or `--input`.)
- Three structs ran `func_002CF978` in the match, `80687760`, `80686168`, `80684B70` (0x15F8 apart), in that order
  each frame.

**Correction (M1):** this was first read as three bots and "H2 holds". It doesn't: RAM snapshots of a later match
found the human's struct running this look, last in the frame ([M1 report](m1_diagnosis.md)). The human here was
being shot, which turns the yaw too. The cause is H1.

M0 is done; M1 continues from it.
