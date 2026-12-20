# M1: why the mouse does nothing in Botmatch (2026-12-19)

**Cause: H1.** Every player in a match, the human and each bot, runs the on-foot look `func_002CF978` once a frame,
in reverse list order: the bots first, player 1 last. The engine's `turok_spring_look` does not know whose look it
is: the first look of the frame takes all the mouse's pending motion (`take()` in
`lib/turok-engine/src/mouse_look.cpp`), so a bot turns by it and player 1 gets nothing. The single held pitch is
shared too, so the hook moves every player's pitch with it. H2, H3 and H4 are ruled out.

## Evidence

Runs with the logging build (`src/game/look_log.cpp`, `T3_LOOK_LOG`) and RAM snapshots (`T3_RAM_DUMP`: a file
`dump.now` in that folder makes the look write RDRAM to `ram_<n>.bin`). Output in `out/m1/` and `out/m1demo/`
(gitignored).

1. **Bloodlust, Danielle on keyboard and mouse, one bot.** Snapshots: still, after 1 s of the right arrow, after
   another 1 s, still again. One float went -1.5707, 2.3999, 6.3705, 6.3705 (+3.97 rad a second, the stick's full
   turn): `8068CE6C`, the yaw (`+0x6C`) of `8068CE00`, with copies at `8068D1D4`, `8068D348`, `8068FA38`, `8068FB48`.
2. That struct runs the hooked look: 1051 entries of `8068CE00`, 1118 of the bot `8068E3F8`, each frame the bot
   first (`ms 55003.4 a0=8068E3F8`, `ms 55003.8 a0=8068CE00`).
3. The attract demo (two bots, M0 report) with a scripted mouse: the first look of each frame turned by all of it,
   428 of 428 calls; the second, 1 of 434.
4. The mouse reaches the engine in a match: every port 1 read logs `taken=1 sens=50 disabled=0 rel=1` (H3).
5. The wheel flag `+0x1354` is 0 in all 3742 looks of the match (H4).

M0's played Botmatch (`look_botmatch.log`, three structs) was misread as three bots: the human there was being shot
and knocked about, which turns the yaw too. Its first-in-the-frame struct was again the highest address, a bot.

## The player struct in a match

Players are `0x15F8` apart, `struct == object` (the look's `s0 == s2`). From the snapshots of the match (human
`8068CE00`, bot `8068E3F8`) and of the attract demo (bots `8068ED60`, `80690358`), each taken twice:

| Offset | Human | Bot (match) | Demo bot 1 | Demo bot 2 | Reading | Status |
|---|---|---|---|---|---|---|
| `+0x146C` | 0 | 1 | 1 | 1 | **is a bot** | candidate (4 structs, 3 runs) |
| `+0x06D4` | 0 | 1 | 0 | 1 | index in the list, port for a human | candidate (a second human not seen) |
| `+0x15EC` | next | 0 | next | 0 | list: next player | candidate |
| `+0x15F0` | 0 | prev | 0 | prev | list: previous player | candidate |
| `+0x13C8` | "1   Danielle" | empty | "Bot " | "Bot " | name | not usable |
| `+0x0E64` | 0 | 1 | 0, then 2 | 0 | changes from frame to frame | not usable |

The look order is the list's reverse: player 1, the head, looks last.

## For M2

- The look hook passes its struct (`s0`). The engine applies the mouse, and holds the pitch, only for the struct of
  the keyboard and mouse player: not a bot (`+0x146C == 0`) and on the mouse's port (`+0x06D4`). Every other look
  leaves the motion for that player and its pitch spring alone, so the bots look as the game does.
- To confirm before relying on them: `+0x146C` and `+0x06D4` in single player (one struct, the hook must still
  apply), and `+0x06D4` with two humans in split screen (needs a second controller).
- The ladder hooks (`func_002D26F4`) get the same treatment: bots climb ladders too (81 ladder calls in this match).
