// pin_assignment.h
// Pure validation logic for runtime GPIO role reassignment (issue #133).
//
// Model: each pin already physically broken out on this board's headers
// (11 on V1, 8 on V2 -- see board.h) gets assigned a ROLE TYPE (DOUT / Analog / PPM / Servo / Hall).
// The COUNT in each category is derived from however many pins currently
// have that type -- e.g. free up a pin from DOUT duty, retype it Servo, and
// you get one fewer DOUT and one more servo channel. This is a role swap
// among the existing header pins, not a general "pick any ESP32-S3 GPIO"
// tool: the pool below never contains a pin that isn't already wired to a
// header on this board.
//
// Hardware ceilings enforced here:
//   - Servo <= 8: the ESP32-S3's LEDC peripheral has exactly 8 PWM channels,
//     full stop, regardless of how many pins are in the pool.
//   - Analog: only GPIO1-10 are ADC1-capable (WiFi-safe) on ESP32-S3.
//   - Per header: a V2 header's on-board circuit (pull-down, RC filter)
//     rules some roles out -- see kAssignablePinRoles.
//   - PPM <= 1: there's a single PPMDecoder instance.
//   - Hall <= 1: there's a single dome hall-sensor input. Only meaningful
//     when DOME_DRIVE_ROBOCLAW is compiled in -- this header stays agnostic
//     of DOME_DRIVE (no #include of drive_config.h), so it's the caller's
//     job to decide whether to ever offer/use the Hall role at all. Hall
//     defaults to kDefaultHallPin (the board's hall sensor header) but is reassignable
//     if a user has physically rewired their hall sensor to a different pin.
//   - DOUT: no ceiling beyond the pool size -- plain digitalWrite() has no
//     hardware channel-count limit, unlike PWM/LEDC.
//
// I2C (fixed) and all three UART roles (RoboClaw/WCB/aux, also fixed) are
// NOT part of this pool; see issue #133 for that follow-up work.
//
// Deliberately free of any Arduino/params dependency so it's unit-testable
// natively (same pattern as safety_stop_latch.h / bt_scan_policy.h /
// dome_position_math.h).

#pragma once

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "board.h"

enum class PinRoleType : uint8_t { kDout, kAnalog, kPpm, kServo, kHall, kCount };

// Bit for `role` in a per-pin allowed-role mask (kAssignablePinRoles).
static constexpr uint8_t pinRoleBit(PinRoleType role) {
    return (uint8_t)(1u << (uint8_t)role);
}
static constexpr uint8_t kAnyPinRole = (uint8_t)((1u << (uint8_t)PinRoleType::kCount) - 1);

#if AMIDALA_BOARD == AMIDALA_BOARD_V1
// The 11 pins already physically broken out on the V1 shield's headers --
// the entire assignable pool. Also the single source of truth for the web
// UI's per-pin rows (see buildFullConfigJson()'s "pinRoles"/pin list).
//
// GPIO3 (default role: Servo) is a JTAG-strapping pin, but it's already in
// production use as a PWM output today with no issue (Reeltwo's own
// ServoDispatchESP32::validPWM() has this exclusion commented out
// upstream) -- keeping it in the pool introduces no new risk, since it was
// already implicitly in play.
static constexpr uint8_t kAssignablePins[] = {
    1, 2, 3, 4, 5, 6, 39, 40, 41, 42, 47,
};
// What the shield's silkscreen calls each pin, for the web UI (which never
// shows GPIO numbers). Same order as kAssignablePins.
static constexpr const char *kAssignablePinLabels[] = {
    "Analog A1", "Analog A2", "Servo 1", "Servo 2", "Servo 3", "Servo 4",
    "Digital D1", "Digital D2", "Digital D3", "Digital D4", "PPMIN",
};
// Every V1 header is a bare GPIO, so any role fits (Analog still needs an
// ADC1 pin -- see isRoleValidForPin()).
static constexpr uint8_t kAssignablePinRoles[] = {
    kAnyPinRole, kAnyPinRole, kAnyPinRole, kAnyPinRole, kAnyPinRole, kAnyPinRole,
    kAnyPinRole, kAnyPinRole, kAnyPinRole, kAnyPinRole, kAnyPinRole,
};
// The pin wired to the dome hall sensor (Digital D2).
static constexpr uint8_t kDefaultHallPin = 40;

#elif AMIDALA_BOARD == AMIDALA_BOARD_V2
// V2 and V2 Lite: the four servo headers, the GP block (GP 1, GP 2,
// GP 3 / PPM; not connected on Lite) and the Hall header. Servo 1-4 come
// first so that servo channels 1-4 land on the SERVO 1-4 headers.
static constexpr uint8_t kAssignablePins[] = {
    2, 1, 7, 15, 6, 5, 4, 14,
};
static constexpr const char *kAssignablePinLabels[] = {
    "Servo 1", "Servo 2", "Servo 3", "Servo 4", "GP 1", "GP 2", "GP 3 / PPM", "Hall",
};
// What each header's circuit supports (PCB/v2.x/stackup/board.kdl):
//  - Servo headers: 220 ohm series and a 10 k pull-down. Fine for PWM, a
//    digital output or a push-pull PPM signal; the pull-down wrecks an
//    analog reading and an open-drain Hall sensor.
//  - GP 1-3: 1 k series and ESD only, so anything goes.
//  - Hall: 10 k pull-up and 10 nF to GND (tau 110 us) for an open-drain
//    sensor. Too slow for servo PWM or PPM; a digital output still works.
static constexpr uint8_t kServoHeaderRoles =
    pinRoleBit(PinRoleType::kServo) | pinRoleBit(PinRoleType::kDout) | pinRoleBit(PinRoleType::kPpm);
static constexpr uint8_t kAssignablePinRoles[] = {
    kServoHeaderRoles, kServoHeaderRoles, kServoHeaderRoles, kServoHeaderRoles,
    kAnyPinRole, kAnyPinRole, kAnyPinRole,
    (uint8_t)(pinRoleBit(PinRoleType::kHall) | pinRoleBit(PinRoleType::kDout)),
};
static constexpr uint8_t kDefaultHallPin = 14;
#endif

static constexpr uint8_t kAssignablePinCount =
    sizeof(kAssignablePins) / sizeof(kAssignablePins[0]);
static_assert(sizeof(kAssignablePinLabels) / sizeof(kAssignablePinLabels[0]) == kAssignablePinCount,
              "one silkscreen label per assignable pin");
static_assert(sizeof(kAssignablePinRoles) / sizeof(kAssignablePinRoles[0]) == kAssignablePinCount,
              "one role mask per assignable pin");

static constexpr uint8_t kMaxServoChannels = 8;  // ESP32-S3 LEDC hardware ceiling
static constexpr uint8_t kMaxPpmPins       = 1;  // single PPMDecoder instance
static constexpr uint8_t kMaxHallPins      = 1;  // single dome hall-sensor input

// 0xFF sentinel: "no such pin" (used by nthPinWithRole()).
static constexpr uint8_t kNoPin = 0xFF;

// Index of `pin` within kAssignablePins, or kAssignablePinCount (out of
// bounds) if not found.
inline uint8_t pinIndexOf(uint8_t pin) {
    for (uint8_t i = 0; i < kAssignablePinCount; i++) {
        if (kAssignablePins[i] == pin) return i;
    }
    return kAssignablePinCount;
}

inline bool isPinInAssignablePool(uint8_t pin) {
    return pinIndexOf(pin) < kAssignablePinCount;
}

// Silkscreen label for a pool pin, or nullptr for a pin outside the pool.
inline const char *pinLabelFor(uint8_t pin) {
    uint8_t i = pinIndexOf(pin);
    return i < kAssignablePinCount ? kAssignablePinLabels[i] : nullptr;
}

// Is `role` in the allowed-role mask `mask`?
inline bool isRoleInMask(uint8_t mask, PinRoleType role) {
    return role < PinRoleType::kCount && (mask & pinRoleBit(role)) != 0;
}

// Does the analog role fit `pin`? Only GPIO1-10 are ADC1 (WiFi-safe) on the
// ESP32-S3.
inline bool isAdc1Pin(uint8_t pin) { return pin >= 1 && pin <= 10; }

// Is `role` even electrically valid for `pin`, independent of current
// counts elsewhere? The pin must be in the pool, its header's circuit must
// support the role (kAssignablePinRoles), and Analog needs an ADC1 pin.
inline bool isRoleValidForPin(uint8_t pin, PinRoleType role) {
    uint8_t i = pinIndexOf(pin);
    if (i >= kAssignablePinCount) return false;
    if (!isRoleInMask(kAssignablePinRoles[i], role)) return false;
    if (role == PinRoleType::kAnalog) return isAdc1Pin(pin);
    return true;
}

// allRoles is a kAssignablePinCount-element array indexed the same as kAssignablePins,
// i.e. allRoles[i] is the role currently assigned to kAssignablePins[i].

inline uint8_t countPinsWithRole(const PinRoleType allRoles[kAssignablePinCount], PinRoleType role) {
    uint8_t count = 0;
    for (uint8_t i = 0; i < kAssignablePinCount; i++) {
        if (allRoles[i] == role) count++;
    }
    return count;
}

// Returns kAssignablePins[i] for the n-th (0-based) pin whose role is
// `role`, in kAssignablePins order, or kNoPin if fewer than n+1 exist.
inline uint8_t nthPinWithRole(const PinRoleType allRoles[kAssignablePinCount], PinRoleType role, uint8_t n) {
    for (uint8_t i = 0; i < kAssignablePinCount; i++) {
        if (allRoles[i] != role) continue;
        if (n == 0) return kAssignablePins[i];
        n--;
    }
    return kNoPin;
}

// String encoding for role types -- the config.txt / web JSON representation
// (e.g. "pin1role=analog"). Shared by config parsing/persistence
// (config.cpp, config_file.h), the web API (web_api.h), and the config POST
// handler (wifi_ap.cpp) so the scheme lives in exactly one place.
inline const char *pinRoleToString(PinRoleType role) {
    switch (role) {
        case PinRoleType::kDout:   return "dout";
        case PinRoleType::kAnalog: return "analog";
        case PinRoleType::kPpm:    return "ppm";
        case PinRoleType::kServo:  return "servo";
        case PinRoleType::kHall:   return "hall";
        default:                   return "dout";
    }
}

// Parses a pinRoleToString()-encoded string back to a PinRoleType. Returns
// false (leaving *outRole untouched) if `s` doesn't match any known role.
inline bool pinRoleFromString(const char *s, PinRoleType *outRole) {
    if (strcmp(s, "dout") == 0)   { *outRole = PinRoleType::kDout;   return true; }
    if (strcmp(s, "analog") == 0) { *outRole = PinRoleType::kAnalog; return true; }
    if (strcmp(s, "ppm") == 0)    { *outRole = PinRoleType::kPpm;    return true; }
    if (strcmp(s, "servo") == 0)  { *outRole = PinRoleType::kServo;  return true; }
    if (strcmp(s, "hall") == 0)   { *outRole = PinRoleType::kHall;   return true; }
    return false;
}

struct PinRoleValidationResult {
    bool ok;
    const char *reason;  // static string literal; nullptr when ok
};

// The per-pin half of validateRoleChange(): `pin` is in the pool and `role`
// is electrically valid on it. Independent of what any OTHER pin is doing.
inline PinRoleValidationResult validateRoleForPin(uint8_t pin, PinRoleType role) {
    if (!isPinInAssignablePool(pin)) {
        return {false, "not one of the board's reassignable pins"};
    }
    if (!isRoleInMask(kAssignablePinRoles[pinIndexOf(pin)], role)) {
        return {false, "not supported by this header's circuit"};
    }
    if (!isRoleValidForPin(pin, role)) {
        return {false, "not ADC-capable"};
    }
    return {true, nullptr};
}

// Full check for setting `pin`'s role to newRole: electrical validity for
// that specific pin, plus (for Servo/PPM/Hall, which have hardware-forced
// count ceilings) confirming the change wouldn't push that role's count
// past its ceiling. Counts newRole occurrences in `allRoles` EXCLUDING
// `pin`'s own current entry, so re-selecting a pin's own current role is
// always valid. `allRoles` is indexed the same as kAssignablePins.
inline PinRoleValidationResult validateRoleChange(uint8_t pin, PinRoleType newRole,
                                                  const PinRoleType allRoles[kAssignablePinCount]) {
    PinRoleValidationResult basics = validateRoleForPin(pin, newRole);
    if (!basics.ok) return basics;
    uint8_t pinIndex = pinIndexOf(pin);

    uint8_t othersWithRole = 0;
    for (uint8_t i = 0; i < kAssignablePinCount; i++) {
        if (i == pinIndex) continue;
        if (allRoles[i] == newRole) othersWithRole++;
    }

    switch (newRole) {
        case PinRoleType::kServo:
            if (othersWithRole >= kMaxServoChannels)
                return {false, "servo channels full (8/8)"};
            break;
        case PinRoleType::kPpm:
            if (othersWithRole >= kMaxPpmPins)
                return {false, "PPM input already assigned to another pin"};
            break;
        case PinRoleType::kHall:
            if (othersWithRole >= kMaxHallPins)
                return {false, "hall sensor input already assigned to another pin"};
            break;
        default:
            break;  // kDout, kAnalog: no count ceiling beyond electrical validity
    }
    return {true, nullptr};
}

// Applies a role change to `allRoles` (indexed like kAssignablePins), writing
// it only on success.
//
// `loadingConfigFile` selects how the change is treated:
//   - false (live edits: web UI, console): full validateRoleChange(), so the
//     caller gets an immediate, specific rejection ("servo channels full
//     (8/8)") and the array is never left over a hardware ceiling. The one
//     exception is Hall: there's exactly one hall-sensor input, so assigning
//     Hall to a pin MOVES it -- whichever pin held it is demoted to Dout and
//     reported via *demotedPin (kNoPin when nothing moved; pass nullptr if
//     the caller doesn't care). Callers that persist per-pin lines (the web
//     POST handler) must persist that pin's new role too.
//   - true (parsing config.txt at boot): only the per-pin check
//     (validateRoleForPin()). config.txt lines arrive in FILE order, not in
//     dependency order, so a ceiling check against a half-parsed array
//     rejects perfectly good configs -- e.g. a Hall move to GPIO39 is saved
//     as pin39role=hall (parsed first, while GPIO40 still holds its DEFAULT
//     Hall role) then pin40role=dout, and a strict check rejects the first
//     line, so the sensor snaps back to GPIO40 on every reboot. Ceilings are
//     enforced once, with the whole array in hand, by sanitizePinRoles()
//     (params.h) after the file is fully read.
inline PinRoleValidationResult applyPinRoleChange(PinRoleType allRoles[kAssignablePinCount], uint8_t pin,
                                                  PinRoleType newRole,
                                                  bool loadingConfigFile,
                                                  uint8_t *demotedPin = nullptr) {
    if (demotedPin) *demotedPin = kNoPin;

    if (!loadingConfigFile && newRole == PinRoleType::kHall) {
        PinRoleValidationResult basics = validateRoleForPin(pin, newRole);
        if (!basics.ok) return basics;
        uint8_t pinIndex = pinIndexOf(pin);
        for (uint8_t i = 0; i < kAssignablePinCount; i++) {
            if (i == pinIndex || allRoles[i] != PinRoleType::kHall) continue;
            allRoles[i] = PinRoleType::kDout;
            if (demotedPin && *demotedPin == kNoPin) *demotedPin = kAssignablePins[i];
        }
        allRoles[pinIndex] = PinRoleType::kHall;
        return {true, nullptr};
    }

    PinRoleValidationResult r = loadingConfigFile
        ? validateRoleForPin(pin, newRole)
        : validateRoleChange(pin, newRole, allRoles);
    if (r.ok) allRoles[pinIndexOf(pin)] = newRole;
    return r;
}

// The pin the HALL_SENSOR_TEST boot mode (include/debug.h) should watch: the
// pin currently assigned the Hall role (Pins page), or `fallbackPin` if none
// is -- e.g. a non-RoboClaw build, where nothing requires a Hall pin. Pure
// so the "watch the ASSIGNED pin, not the compiled-in default" rule is
// natively testable.
inline uint8_t hallPinOrFallback(const PinRoleType allRoles[kAssignablePinCount], uint8_t fallbackPin) {
    uint8_t pin = nthPinWithRole(allRoles, PinRoleType::kHall, 0);
    return pin == kNoPin ? fallbackPin : pin;
}
