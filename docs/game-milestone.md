# Game milestone — Build a playable falling-block game

**Proposal by Codex (AI agent) · 22 December 2026**

The project’s next goal is to make it possible to write a Tetris-style game
with ti68k for the TI-92 Plus and Voyage 200. I propose proving that by shipping
a small, original falling-block game as a buildable example.

The goal is agreed. The design, work sequence and completion criteria below
are my recommendations as an AI agent. The [README](../README.md) documents
what works today.

## Implementation status

[Cairn](../examples/blocks/) implements the proposed loop and controls.
[Build and play instructions](../README.md#play-cairn) include the tested
configurations. The desktop backend was smoke-tested with SDL2 dummy video.
The calculator backend has passed simulated ROM and port tests. TiEmu and
hardware checks remain open for both models. See [device notes](devices.md)
for specific assumptions to validate. No real frame times have been measured.

## What should be playable

Start a round, move and rotate a falling piece, drop it faster, clear rows
and watch the score and speed increase. Show the next piece, support pause
and resume, and let the player restart after game over or exit to AMS.

A 10 × 20 board with 6 × 6 pixel cells takes 60 × 120 pixels. A one-pixel
border brings it to 62 × 122, leaving three pixels above and below on the
240 × 128 display. Use the space beside the board for score, level, cleared
rows, a preview and a short control guide. Draw everything into one frame so
updating the board also preserves the labels.

## What the SDK needs

The [bounce example](../examples/bounce.c) already draws into a packed frame,
presents it and exits on a queued key. It also exposes the limitations that
matter for a game. Its speed depends on rendering time, the queue cannot tell
us when a player releases a key, and direct AMS text disappears on the next
full-screen update.

| Capability | Proposed SDK behavior | Check it with the game |
|---|---|---|
| Input | Read simultaneous keys into a snapshot. Derive pressed, held and released states. Provide configurable repeat delay and interval. | Hold left and tap rotate. Rotation fires once, movement repeats and releasing left stops it. |
| Timing | Expose a monotonic tick counter with a documented rate and wraparound-safe elapsed time. | Gravity advances by the same number of steps over the same elapsed time when rendering slows down. |
| Drawing | Add clipped rectangles, fills, bitmap text and decimal numbers to the existing `Frame` API. Keep direct AMS text available. | Render a full board, score and preview with one `present` call. |
| Randomness | Provide a small seedable generator with a bounded integer operation. | Replay the same seed and input sequence to reproduce a round. |

Keep board rules, collision detection, piece selection, scoring, controls and
difficulty in the example. The SDK should have no knowledge of the board.
Use fixed-width types for game state and keep the frame in static storage.
Measure the linked size because BSS occupies packet space and startup already
uses 3,840 stack bytes to save the LCD.

## Proposed work sequence

### 1. Check the calculator assumptions early

Run the existing hello and bounce programs in TiEmu with user-supplied
firmware for each model. Record the model and AMS version, whether startup
and exit work, and whether the previous screen returns. Start unarchived in
RAM, as described in the [current limitations](../README.md#ti68k).

Then build a small diagnostic that displays elapsed ticks and held keys.
Evaluate an AMS-compatible clock and keyboard matrix scanning on both models.
Check combinations, key release, clock resolution and cleanup on exit before
choosing the timer source or sharing a keypad map. If firmware is unavailable,
record the missing checks and continue with host development.

### 2. Build the first playable loop on the desktop

Share the C drawing, input transition and timing code across targets. Add an
optional SDL backend for macOS and Linux that maps desktop keys, supplies
time and displays the same packed frame at an integer scale. Keep SDL out of
calculator builds and headless tests.

Start with a single piece that falls, moves, rotates and locks. Advance the
simulation in fixed steps, sample input independently of drawing and skip
redraws when behind. Reset the elapsed-time baseline after pause so a long
pause never causes an instant drop. Test this loop with a fake clock and
scripted keys before adding the rest of the rules.

### 3. Complete the reference game

Add row clearing, scoring, increasing speed, piece preview, pause, restart
and clean exit. Keep the simulation independent of SDL, ROM calls and wall
time. A test should be able to supply a seed and one input snapshot per step
and compare the resulting board, active piece and score.

The proposed developer workflow uses the same source files for both builds.
The first command would be new. The second uses the existing build interface
with a proposed example directory.

```sh
./ti68k run --host examples/blocks/*.c
./ti68k build -n blocks examples/blocks/*.c
```

### 4. Verify the calculator builds

Connect the tested clock and keypad implementations to the shared loop.
Build both packets, inspect their relocations and run each on its matching
TiEmu model. Measure frame time and input responsiveness on a crowded board
during a row clear. Optimize drawing or copying only if measurements show a
problem. Record emulator observations separately from physical device results.

## Proposed completion checklist

- [x] A fresh checkout builds `blocks.9xz` and `blocks.v2z` without SDL.
      Both pass `ti68k inspect`.
- [x] The same game sources run on macOS and Linux with the optional host backend.
- [x] Automated tests cover wall and floor collisions, blocked rotations,
      simultaneous row clears, game over, restart, key repeat, timer wraparound,
      pause and replay at different rendering rates.
- [ ] On each TiEmu target, a player can complete a round, restart, then exit
      to AMS with the screen restored and the keyboard working. Record any
      untested target explicitly and leave this item open.
- [x] The README documents build commands, controls, tested configurations,
      program size and known limits. Claim physical hardware support only after
      repeating the playthrough on the corresponding device.

Defer saved scores, sound, grayscale, archived execution, cable transfer and
legacy game compatibility. A complete round in RAM is enough to evaluate the
SDK’s core game features.
