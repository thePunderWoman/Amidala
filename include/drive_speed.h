// drive_speed.h
// The drive speed cap the droid is running at right now, kept apart from the
// configured boot value (params.driveSpeedPct, config key drivespeedpct=).
//
// The two used to be one field, so the web UI's "at boot" setting showed
// whatever the speed buttons had last stepped it to. Now:
//   - params.driveSpeedPct is only the boot value. Only config.txt and the
//     web UI set it; the speed buttons never touch it.
//   - DriveSpeedCap holds the current value. It starts from the boot value at
//     every boot (reset()), the speed buttons step it (step()), and nothing
//     saves it.
//
// Header-only and Arduino-free, so it's covered natively
// (test/test_drive_speed).
#pragma once

#include <stdint.h>

#include "step_value.h"

class DriveSpeedCap {
public:
  static constexpr uint8_t kMaxPct = 100;

  // Start from the configured boot value (clamped to 0-100).
  void reset(uint8_t bootPct) { fCurrentPct = bootPct > kMaxPct ? kMaxPct : bootPct; }

  // A speed up/down press: move by stepPct, clamped to 0-100.
  void step(uint8_t stepPct, bool up) { fCurrentPct = stepValue(fCurrentPct, stepPct, up); }

  // Percentage of MAXIMUM_SPEED the drive is capped at right now.
  uint8_t currentPct() const { return fCurrentPct; }

private:
  uint8_t fCurrentPct = kMaxPct;
};
