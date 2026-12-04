// status_led.h
// Blink pattern for the V2 board's STATUS LED (STATUS_LED_PIN, pin_config.h).
//
//   - Solid on from power-up until setup() finishes: a board that stays lit
//     is stuck in boot (no SD card, a crash loop, ...).
//   - Then a double-blink heartbeat every 2 s while loop() runs: a board
//     whose LED stops blinking has hung.
//
// Pure (no Arduino calls) so the pattern is natively testable; the .ino
// drives the pin from it.

#pragma once

#include <stdint.h>

static constexpr uint32_t kStatusLedPeriodMs = 2000;  // one heartbeat
static constexpr uint32_t kStatusLedBlinkMs  = 80;    // each blink's on-time
static constexpr uint32_t kStatusLedGapMs    = 160;   // between the two blinks

// Whether the LED should be lit at `nowMs` (millis()). `booted` is false
// until setup() has finished.
inline bool statusLedOn(bool booted, uint32_t nowMs) {
    if (!booted) return true;
    const uint32_t t = nowMs % kStatusLedPeriodMs;
    const uint32_t secondBlink = kStatusLedBlinkMs + kStatusLedGapMs;
    return t < kStatusLedBlinkMs || (t >= secondBlink && t < secondBlink + kStatusLedBlinkMs);
}
