# Touchless rhythm game — Larine's modules

## Build and run in MCUXpresso

1. Start with a copy of the Lab 2 project so the KL46Z startup files, CMSIS
   headers, and board clock configuration are available.
2. Copy this folder’s `source/` into the MCUXpresso project and place
   your Lab 2 `led_lowlevel.s` in `source/display/`. Add
   `source/game`, `source/display`, `source/board`, and `source/sensors`
   to the compiler include paths. Build with GNU C11 or newer. Exclude the old lab mains,
   any old PIT handler, and any optional Lab 2 PWM code that needs the PIT.
   The new program owns both PIT channels. The startup clock must match the
   clock your Lab 2 assembly was timed for. The default PIT bus clock is
   15 MHz. Set `RHYTHM_PIT_HZ` in the compiler preprocessor settings if
   your lab project uses a different bus clock.
3. Check the driver connection in `matrix_port.c` against your Lab 2 files.
   This adapter calls the assembly symbol `set_led` once per pixel. It
   assumes that routine accepts a single 32-bit packed argument in R0,
   emits exactly 24 bits with no per-pixel reset delay, preserves the
   interrupt mask, and drives PTE3. The default argument is
   `0x00GGRRBB`. Compare the actual struct layout and shift order in
   your `led.h` and assembly, then adjust the three `LAB2_*_SHIFT`
   constants if the packing differs. Use the panel's verified power
   and level-shifted data connection with a common ground.
4. Do a matrix-only test by excluding `source/main.c`, adding
   `bringup/matrix_check.c` to the build, and defining `RHYTHM_MATRIX_CHECK`. The test draws red at top left, green at top
   right, blue at bottom left, white at bottom right, and amber just
   below red. Color mismatches point to color packing. Position
   mismatches point to the mapping flags in `display.c`, which defaults
   to a horizontal serpentine panel starting at the top left.
5. Re-enable `main.c` and remove `RHYTHM_MATRIX_CHECK`. SW1 starts
   or restarts a round. While playing, SW1 hits left and SW3 hits right.
   The first two notes arrive at 1 s and 2 s. At 6 s, both lanes have a
   note. The left notes are blue, right notes are pink, and the yellow
   line is the target. The final number appears after 30 seconds.

## Scoring

A same-lane hit within 100 ms of the target earns two points. A hit more
than 100 ms away and within 200 ms earns one point. A note is missed
after its 200 ms late window expires. Each press or hand entry can
score one note. With the included 43-note chart, the maximum is 86.

To edit the chart, change `chart` in `game.c`. Keep note times at or
after the travel time (750 ms) and their late windows inside the round.
The numeric score display fits scores from 0 to 99.

## Connect Ajaa's sensor code

In `main.c`, retain SW1 for starting and restarting. During play, replace
the two button hit calls with Ajaa's timestamped events. Use the same
`board_millis()` clock when detecting hand entry. Pass left as
`GAME_LEFT` and right as `GAME_RIGHT`.

Drain pending hit events before advancing the game with
`game_update(now)`. If sensor polling happens in the main loop, read
`now` again after polling so the update uses current time. If moving
sensor polling to a separate task, pass the events through a synchronized
queue and keep game and display calls in the game task.

## Files

Put Ajaa’s driver and input code in `source/sensors/`. Keep your existing
MCUXpresso project settings, startup, and CMSIS files in their current paths.

- `game.c/.h` contain the note chart, timing, scoring, states, and drawing.
- `display.c/.h` contain the framebuffer and row/column mapping.
- `matrix_port.c/.h` connect the framebuffer to the Lab 2 assembly.
- `board.c/.h` provide the PIT clock and button press edges.
- `main.c` runs a button-controlled game.
- `matrix_check.c` is the optional matrix bring-up program.
