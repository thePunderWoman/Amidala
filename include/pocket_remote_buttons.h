// pocket_remote_buttons.h
// Whether the XBee drive/dome remote objects' own buttons decide the state
// of the alt or mute button.
//
// DriveController (drive remote, buttons 1-5) and DomeController (dome
// remote, buttons 6-9) read the alt button straight off their remote's
// buttons, and clear alt/mute state when that remote disconnects. That's
// right for XBee pocket remotes (and RC mode), whose buttons are those
// numbers. Snips feeds the same remote objects only its sticks (see
// snips_drive.h), so their buttons are always released, while Snips' own
// button numbers 1-8 (the right controller's macros, bumper and stick click)
// overlap 1-9. Without this check, a Snips alt button there (e.g. the right
// bumper, 7) was overwritten with "released" on every tick, so alt never
// held. SnipsRemote handles Snips' alt and mute buttons itself.
//
// Header-only and Arduino-free, so it's covered natively
// (test/test_pocket_remote_buttons).
#pragma once

// True if `num` (an altbtn/mutebutton value) is in [first, last] and the
// pocket remote's buttons are real, i.e. Snips isn't the active controller.
inline bool pocketRemoteOwnsButton(bool snipsActive, int num, int first, int last) {
  return !snipsActive && num >= first && num <= last;
}

// The Bluetooth gamepad dispatches through XBee numbering (1-5, 10-13, see
// bt_gamepad.h). Under Snips those numbers are other buttons (1-5 are the
// right controller's macros, 10-13 the left's), so a BT press would fire a
// Snips button's action, set alt or count toward mute. The gamepad's buttons
// (and its R3 gesture input) are ignored while Snips is the active
// controller; its sticks still work as a guest stick.
inline bool btGamepadOwnsButtons(bool snipsActive) {
  return !snipsActive;
}
