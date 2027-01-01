# Light effects: build plan

> For agentic workers: use superpowers:executing-plans. Each task is test first.

**Goal:** the effects of `docs/superpowers/specs/2027-01-01-light-effects-design.md`, built and tested on the Mac. Not flashed.

**Spec:** that design. It wins over this plan.

## Global constraints

- `lib/SmokeCell`: plain C++17, no Arduino, no heap, no floats. `loop()` never blocks.
- Every line of before does the same as before, and `#SMQ` and `#SMI` keep their form.
- No dim pin is let go while the lights' relay is closed. No limits on time or heat.

## Task 1: commands (`command.h`, `command.cpp`, `test_command.cpp`)

- `Verb` gains `Glow, Pulse, Flicker, Sparks, Chase`. `Command` gains `uint8_t brightness` (1 to 100) and `uint32_t up, down`
  (seconds). `speed` is flashes a second, seconds per breath, or lights a second.
- Values as in the design's table, left out from the right. Chase with one light is refused.

## Task 2: levels (`light.h`, `light.cpp`, `cell.*`, `test_light.cpp`, `test_cell.cpp`)

- `Timer` and `Light` move to `light.h`. `uint16_t Light::level(uint32_t nowMs)`: 0 to `FULL` = 1000, finer than the command's
  1 to 100 so that slow fades don't step. `void Light::start(const Command&, uint8_t index, uint32_t nowMs)`.
- `Pins::left, middle, right` become `uint16_t` levels. `POWER_OFF_MS` becomes 8.
- Hashes of ten present lines, recorded from the code before this change, must come out the same.

## Task 3: pins (`outputs.*`, `test_outputs.cpp`, `test/fake/`)

- `uint32_t outputs::duty(uint16_t level)`: square, 14 bits, 500 Hz; 1000 is always high; above 0 never less than `MIN_DUTY`.
- Pulse channels are attached in `begin()` with the relay open. All-off puts the pins on a plain LOW with
  `gpio_set_direction()`, which never lets go of them. The next `write()` gives them back to the pulses before the relay closes.
- If the pulse hardware can't be set up, the relay never closes: no light, and no open pin under power.

## Task 4: docs, USB help, catalog entry. Task 5: build, all checks, fresh review.

## Review focus

- A restart or update in the middle of an effect. An effect started while the relay is opening.
- Times of 99999 s, the clock starting over, fades longer than the time, brightness 1.
