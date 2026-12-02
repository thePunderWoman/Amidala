// loop_stats.h
// Main-loop and Snips link timing, reported by GET /api/perf, so latency
// can be measured on the droid: how long one pass of the main loop takes
// (the delay before a received uplink can act), and how many Snips
// uplinks and downlinks go through each second.
//
// Pure and Arduino-free, so it's covered natively (test/test_loop_stats).
// Counts are gathered over a window of kWindowMs and published when it
// closes; the reported numbers are always the last full window.
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

class LoopStats {
public:
  static constexpr uint32_t kWindowMs = 1000;

  struct Window {
    uint32_t passes = 0;         // main-loop passes in the window
    uint32_t maxPassUs = 0;      // longest single pass
    uint32_t totalPassUs = 0;    // for the average
    uint32_t maxFramesPerPass = 0;  // most XBee frames read in one pass
    uint32_t uplinks[2] = {0, 0};   // Snips uplinks per side (0 right, 1 left)
    uint32_t downlinks[2] = {0, 0};

    uint32_t avgPassUs() const { return passes ? totalPassUs / passes : 0; }

    // The JSON GET /api/perf returns, per second: loop passes, average and
    // longest pass (microseconds), most XBee frames read in one pass, and
    // Snips uplinks/downlinks per side. Returns the length written, like
    // snprintf.
    int formatJson(char *buf, size_t size) const {
      return snprintf(buf, size,
                      "{\"windowms\":%u,\"passes\":%u,\"avgpassus\":%u,"
                      "\"maxpassus\":%u,\"maxframes\":%u,"
                      "\"uplinks\":{\"right\":%u,\"left\":%u},"
                      "\"downlinks\":{\"right\":%u,\"left\":%u}}",
                      (unsigned)kWindowMs, (unsigned)passes, (unsigned)avgPassUs(),
                      (unsigned)maxPassUs, (unsigned)maxFramesPerPass,
                      (unsigned)uplinks[0], (unsigned)uplinks[1],
                      (unsigned)downlinks[0], (unsigned)downlinks[1]);
    }
  };

  // Call once per main-loop pass with when it started and ended (micros()),
  // and the current millis(). Closes the window when kWindowMs has passed.
  void endPass(uint32_t startUs, uint32_t endUs, uint32_t nowMs) {
    const uint32_t us = endUs - startUs;  // wraparound-safe
    fCurrent.passes++;
    fCurrent.totalPassUs += us;
    if (us > fCurrent.maxPassUs) fCurrent.maxPassUs = us;
    if (!fStarted) {
      fStarted = true;
      fWindowStartMs = nowMs;
    } else if (nowMs - fWindowStartMs >= kWindowMs) {
      fLast = fCurrent;
      fCurrent = Window();
      fWindowStartMs = nowMs;
      fHaveLast = true;
    }
  }

  void framesRead(uint32_t count) {
    if (count > fCurrent.maxFramesPerPass) fCurrent.maxFramesPerPass = count;
  }
  void uplink(unsigned side) {
    if (side < 2) fCurrent.uplinks[side]++;
  }
  void downlink(unsigned side) {
    if (side < 2) fCurrent.downlinks[side]++;
  }

  // The last full window; all zeros until the first one closes.
  const Window &last() const { return fLast; }
  bool haveLast() const { return fHaveLast; }

private:
  Window fCurrent;
  Window fLast;
  uint32_t fWindowStartMs = 0;
  bool fStarted = false;
  bool fHaveLast = false;
};
