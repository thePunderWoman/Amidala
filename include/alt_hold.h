// alt_hold.h
// Whether the alt button is held, tracked per controller.
//
// Several controllers can report the alt button: the XBee drive remote, the
// XBee dome remote, Snips and the Bluetooth gamepad. Each one reports its
// own state every time it updates, and "released" is a report too. With a
// single shared flag, the last controller to update won, so one that wasn't
// holding alt (or didn't even have the alt button) cleared another's hold.
// That's how the Snips right bumper (button 7) never engaged alt: the dome
// remote object wrote "released" on every tick.
//
// AltHold keeps one bit per controller. Alt is held while any of them holds
// it, and a controller can only clear its own bit, so one controller's
// updates or disconnect can't cancel another's hold.
//
// The mask is atomic because the Bluetooth gamepad reports from the BLE
// task, not the main loop, and a plain read-modify-write there could drop
// another controller's update.
//
// Header-only and Arduino-free, so it's covered natively
// (test/test_alt_hold).
#pragma once

#include <stdint.h>
#include <atomic>

enum class AltSource : uint8_t {
  XBeeDrive = 0,  // DriveController (XBee drive remote, buttons 1-5)
  XBeeDome,       // DomeController (XBee dome remote, buttons 6-9)
  Snips,          // SnipsRemote (whichever side owns the alt button)
  BTGamepad,      // BTGamepad (buttons 1-5, 10-13)
  Count
};

class AltHold {
public:
  void set(AltSource src, bool held) {
    uint32_t bit = bitFor(src);
    if (held) fMask.fetch_or(bit);
    else      fMask.fetch_and(~bit);
  }

  bool held() const { return fMask.load() != 0; }

  bool heldBy(AltSource src) const { return (fMask.load() & bitFor(src)) != 0; }

private:
  static uint32_t bitFor(AltSource src) { return 1u << (uint8_t)src; }
  std::atomic<uint32_t> fMask{0};
};
