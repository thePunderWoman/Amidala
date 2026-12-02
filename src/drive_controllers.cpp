#include "debug.h"
#include "controller.h"
#include "button_dispatch.h"
#include "pocket_remote_buttons.h"

// Snips is the active controller: the drive/dome remote objects carry only
// its sticks, not its buttons (see pocket_remote_buttons.h).
static bool snipsActive(const AmidalaController *driver) {
  return driver->params.controllertype == CONTROLLER_TYPE_SNIPS;
}

#ifdef USE_VOLUME_WHEEL_DEBUG
#define VOLUME_WHEEL_DEBUG_PRINT(raw, vol) \
    do { \
        DEBUG_PRINT("volwheel raw="); DEBUG_PRINT(raw); \
        DEBUG_PRINT(" vol="); DEBUG_PRINTLN(vol); \
    } while (0)
#define VOLUME_WHEEL_DEBUG_SKIP(raw) \
    do { DEBUG_PRINT("volwheel raw="); DEBUG_PRINT(raw); DEBUG_PRINTLN(" (skipped)"); } while (0)
#else
#define VOLUME_WHEEL_DEBUG_PRINT(raw, vol) do {} while (0)
#define VOLUME_WHEEL_DEBUG_SKIP(raw)       do {} while (0)
#endif

// ---------------------------------------------------------------------------
// Button numbering (1-based, matches B[]/LB[]/AB[] indices):
//   Drive stick: triangle=1, circle=2, cross=3, square=4, l3=5
//   Dome  stick: triangle=6, circle=7, cross=8, square=9
//   (Dome l3 is reserved for gesture input and cannot be configured as
//   the alt or mute button.)
//
// DISPATCH_BUTTON: on button_up, route to alt layer or normal layer.
//   Suppresses the button entirely if it is the configured alt modifier.
// DISPATCH_LONG: on long_button_up, only fires when alt is not held.
//   Suppresses long-press for the alt button itself.
//
// DRIVE_BTNFIELD / DOME_BTNFIELD: extract a boolean from a Ps3ButtonData
//   struct by button number, avoiding repetitive switch blocks.
// ---------------------------------------------------------------------------

#define DISPATCH_BUTTON(btnfield, num, altbtn, altHeld)                        \
  dispatchButtonPress(*fDriver, num, event.button_up.btnfield, false, altbtn, altHeld)

#define DISPATCH_LONG(btnfield, num, altbtn, altHeld)                         \
  dispatchButtonPress(*fDriver, num, false, event.long_button_up.btnfield, altbtn, altHeld)

// Map drive-stick button number (1–5) to a field in a Ps3ButtonData struct.
#define DRIVE_BTNFIELD(num, btns) \
  ((num)==1?(btns).triangle:(num)==2?(btns).circle:(num)==3?(btns).cross:(num)==4?(btns).square:(btns).l3)

// Map dome-stick button number (6–9) to a field in a Ps3ButtonData struct.
#define DOME_BTNFIELD(num, btns) \
  ((num)==6?(btns).triangle:(num)==7?(btns).circle:(num)==8?(btns).cross:(btns).square)

// ---------------------------------------------------------------------------
// DriveController
// ---------------------------------------------------------------------------

void DriveController::notify() {
  uint32_t lagTime = millis() - lastPacket;
  if (event.analog_changed.button.l2) {
    fDriver->setDriveThrottle(float(state.analog.button.l2) / 255.0);
  }
  if (lagTime > 5000) {
    DEBUG_PRINTLN("More than 5 seconds. Disconnect");
    fDriver->emergencyStop();
    fSafetyStop.trip();
    disconnect();
  } else if (lagTime > 500) {
    DEBUG_PRINTLN("It has been 500ms. Shutdown motors");
    fDriver->emergencyStop();
    fSafetyStop.trip();
  } else {
    // Packets are flowing normally again -- if the lag-based safety stop
    // above had tripped, undo it. Without this, a drop just under the
    // failsafe timeout (params.fst) never reaches onConnect() (the only
    // other path that re-enables the drive), so the drive stayed disabled
    // until the remote was fully power-cycled even though input kept working.
    if (fSafetyStop.recover()) {
      DEBUG_PRINTLN("Signal recovered. Re-enabling drive");
      fDriver->enableController();
    }

    // ---- Alt-button state (drive buttons 1–5) --------------------------------
    // Not for Snips: see pocket_remote_buttons.h.
    int altbtn = fDriver->params.altbtn;
    if (pocketRemoteOwnsButton(snipsActive(fDriver), altbtn, 1, 5))
      fDriver->setAltHeld(AltSource::XBeeDrive, DRIVE_BTNFIELD(altbtn, state.button));
    bool altHeld = fDriver->isAltHeld();

    // ---- Button dispatch -----------------------------------------------------
    DISPATCH_BUTTON(triangle, 1, altbtn, altHeld);
    DISPATCH_BUTTON(circle,   2, altbtn, altHeld);
    DISPATCH_BUTTON(cross,    3, altbtn, altHeld);
    DISPATCH_BUTTON(square,   4, altbtn, altHeld);
    DISPATCH_BUTTON(l3,       5, altbtn, altHeld);

    DISPATCH_LONG(triangle, 1, altbtn, altHeld);
    DISPATCH_LONG(circle,   2, altbtn, altHeld);
    DISPATCH_LONG(cross,    3, altbtn, altHeld);
    DISPATCH_LONG(square,   4, altbtn, altHeld);
    DISPATCH_LONG(l3,       5, altbtn, altHeld);

    // ---- Double-press mute detection (buttons 1–5) ---------------------------
    int muteBtn = fDriver->params.mutebutton;
    if (muteBtn >= 1 && muteBtn <= 5 && DRIVE_BTNFIELD(muteBtn, event.button_up))
      fDriver->noteMuteBtnUp();
  }
}

void DriveController::onConnect() {
  DEBUG_PRINTLN("Drive Stick Connected");
  fDriver->enableController();
}

void DriveController::onDisconnect() {
  DEBUG_PRINTLN("Drive Stick Disconnected");
  // Clear alt state if the alt button is on this controller (not for Snips,
  // whose buttons SnipsRemote tracks -- see pocket_remote_buttons.h).
  int altbtn = fDriver->params.altbtn;
  if (pocketRemoteOwnsButton(snipsActive(fDriver), altbtn, 1, 5))
    fDriver->setAltHeld(AltSource::XBeeDrive, false);
  int muteBtn = fDriver->params.mutebutton;
  if (pocketRemoteOwnsButton(snipsActive(fDriver), muteBtn, 1, 5))
    fDriver->resetMutePressTimer();
  fDriver->disableController();
}

// ---------------------------------------------------------------------------
// DomeController
// ---------------------------------------------------------------------------

void DomeController::addGesture(char ch) {
  if (size_t(fGesturePtr - fGestureBuffer) < sizeof(fGestureBuffer) - 1) {
    *fGesturePtr++ = ch;
    *fGesturePtr = '\0';
    fGestureTimeOut = millis() + fDriver->params.gesturetimeout;
  }
}

void DomeController::notify() {
  uint32_t lagTime = millis() - lastPacket;

#if DOME_DRIVE == DOME_DRIVE_ROBOCLAW
  // Random mode drives the dome autonomously and never reads the joystick,
  // so a stale/lost controller signal isn't an unsafe condition for it the
  // way it is for direct manual driving. Skip the connection-loss safety
  // stop entirely while it's active -- otherwise "turn on random mode,
  // power off the remote, walk away" (the whole point of the mode) instead
  // stops the dome until the remote reconnects (issue #162).
  if (fDriver->fDomeDrive->isRandomMode()) {
    fSafetyStop.recover();  // consume any stale trip so it can't resurface later
    if (lagTime <= 500)
      process();
    return;
  }
#endif

  if (lagTime > 5000) {
    DEBUG_PRINTLN("More than 5 seconds. Disconnect");
    fDriver->domeEmergencyStop();
    fSafetyStop.trip();
    disconnect();
  } else if (lagTime > 500) {
    DEBUG_PRINTLN("It has been 500ms. Shutdown motors");
    fDriver->domeEmergencyStop();
    fSafetyStop.trip();
  } else {
    // Packets are flowing normally again -- if the lag-based safety stop
    // above had tripped, undo it. Without this, a drop just under the
    // failsafe timeout (params.fst) never reaches onConnect() (the only
    // other path that re-enables the dome), so it stayed disabled until the
    // remote was fully power-cycled even though input kept working.
    // recover() always consumes the trip so a stale flag doesn't leak into
    // whatever happens after a gesture, but skip the actual re-enable while
    // a gesture is being collected -- that's an intentional disable (see
    // process() below) that manages its own enable/disable independent of
    // connection state.
    if (fSafetyStop.recover() && !fGestureCollect) {
      DEBUG_PRINTLN("Signal recovered. Re-enabling dome");
      fDriver->enableDomeController();
    }
    process();
  }
}

void DomeController::process() {
  if (event.analog_changed.button.l1) {
    /* Volume — skip the release event (raw==0) to avoid zeroing volume */
    uint8_t raw = state.analog.button.l1;
    if (raw > 0) {
      uint8_t vol = map(raw, 0, 255, 0, 100);
      VOLUME_WHEEL_DEBUG_PRINT(raw, vol);
      if (fDriver->isAltHeld())
        fDriver->setAltVolumeNoResponse(vol);
      else
        fDriver->setVolumeNoResponse(vol);
    } else {
      VOLUME_WHEEL_DEBUG_SKIP(raw);
    }
  }
  if (event.analog_changed.button.l2) {
    /* Throttle */
    fDriver->setDomeThrottle(float(state.analog.button.l2) / 255.0);
  }

  // ---- Alt-button state (dome buttons 6–9) ----------------------------------
  // Not for Snips: its right bumper is button 7, and this remote's buttons
  // are always released there (see pocket_remote_buttons.h).
  int altbtn = fDriver->params.altbtn;
  if (pocketRemoteOwnsButton(snipsActive(fDriver), altbtn, 6, 9))
    fDriver->setAltHeld(AltSource::XBeeDome, DOME_BTNFIELD(altbtn, state.button));

  // ---- Alt dome-stick mode --------------------------------------------------
  // altdomestick=1: while alt is held, engage abs-stick mode on the dome.
  // When alt is released the mode is restored (if we engaged it).
#if DOME_DRIVE == DOME_DRIVE_ROBOCLAW
  if (fDriver->params.altbtn != 0 && fDriver->params.altdomestick == 1) {
    bool altHeld = fDriver->isAltHeld();
    if (altHeld && !fAltEngagedAbsStick
        && fDriver->fDomeDrive->isHomed()
        && fDriver->fDomeDrive->isCalibrated()
        && !fDriver->fDomeDrive->isAbsoluteStickMode()
        && !fDriver->fDomeDrive->isRandomMode()) {
      fDriver->fDomeDrive->enableAbsoluteStickMode();
      fAltEngagedAbsStick = true;
    } else if (!altHeld && fAltEngagedAbsStick) {
      fDriver->fDomeDrive->disableAbsoluteStickMode();
      fAltEngagedAbsStick = false;
    }
  }
#endif

  if (!fGestureCollect && !event.button_up.l3) {
    bool altHeld = fDriver->isAltHeld();

    DISPATCH_BUTTON(triangle, 6, altbtn, altHeld);
    DISPATCH_BUTTON(circle,   7, altbtn, altHeld);
    DISPATCH_BUTTON(cross,    8, altbtn, altHeld);
    DISPATCH_BUTTON(square,   9, altbtn, altHeld);

    DISPATCH_LONG(triangle, 6, altbtn, altHeld);
    DISPATCH_LONG(circle,   7, altbtn, altHeld);
    DISPATCH_LONG(cross,    8, altbtn, altHeld);
    DISPATCH_LONG(square,   9, altbtn, altHeld);

    // ---- Double-press mute detection (buttons 6–9) -------------------------
    int muteBtn = fDriver->params.mutebutton;
    if (muteBtn >= 6 && muteBtn <= 9 && DOME_BTNFIELD(muteBtn, event.button_up))
      fDriver->noteMuteBtnUp();
    return;
  }

  feedGestureInput(event.button_up.l3, state.analog.stick.lx, state.analog.stick.ly,
                    event.button_up.triangle, event.button_up.circle,
                    event.button_up.cross, event.button_up.square);
}

void DomeController::feedGestureInput(bool stickUp, int8_t stickX, int8_t stickY,
                                       bool tapA, bool tapB, bool tapC, bool tapD) {
  if (!fGestureCollect) {
    if (!stickUp) return;
    DEBUG_PRINTLN("GESTURE START COLLECTING");
    // Also always-on (not just DEBUG_PRINTLN, which needs USE_DEBUG) --
    // start/timeout transitions previously left no trace in the field, so
    // there was no way to tell a real idle timeout apart from the main
    // loop just having been busy long enough to blow through the window
    // mid-draw, silently ending collection and shifting every start/end
    // click pairing after it by one (reported after #163 shipped).
    fDriver->fConsole.println("GESTURE: start");
    fDriver->disableDomeController();
    fGestureCollect = true;
    resetGestureState();
    fGestureTimeOut = millis() + fDriver->params.gesturetimeout;
    return;
  } else if (stickUp) {
    // Checked ahead of the idle-timeout below on purpose (issue #172 field
    // report): fGestureTimeOut is a deadline relative to the *last stroke*,
    // not a cap on total draw time, but the two checks used to run in the
    // other order -- so an end press landing on the same animate() cycle the
    // deadline happened to already be past (a careful multi-stroke gesture,
    // or just a pause before the final click) fell into the timeout branch
    // instead, which never looks at stickUp. The gesture was silently
    // discarded and the click that was meant to end it did nothing, reading
    // in the field as "gestures need a long wait before the next one
    // registers." Ending must win whenever the stick was actually just
    // released, regardless of how close to (or past) the deadline that
    // happened.
    trimTrailingCenter();
    fDriver->enableDomeController();
    fGestureCollect = false;
    // A gesture is allowed to end while the stick is still deflected (it's
    // whatever happened between the two clicks, not required to end
    // centered) -- so fGestureAxis can't rely on the stick recentering to
    // get cleared. Clear it unconditionally right here, the instant
    // collection ends, rather than deferring to the next resetGestureState()
    // -- left stuck, the very next gesture's direction detection (gated on
    // `!fGestureAxis`) would never fire and it would always submit empty.
    //
    // Diagnostic: if fGestureAxis is still set here, the stick was never
    // observed centered after the last stroke -- direction detection below
    // has been gated off (blocking any further strokes) for however long
    // that's been true, which would silently collapse a multi-stroke
    // gesture down to just its first stroke. Log it so the field data
    // shows how close the stick actually got.
    if (fGestureAxis) {
      fDriver->fConsole.println("GESTURE: ended mid-stroke '" + String(fGestureAxis) +
                                "' (never recentered; min|lx|=" + String(fGestureMinAbsLx) +
                                " min|ly|=" + String(fGestureMinAbsLy) + ")");
    }
    fGestureAxis = 0;
    // A physical click can complete a capture that was started from the web
    // UI (issue #138: "click done or press L3") -- in that case the result
    // is parked for the browser's status poll instead of being dispatched as
    // a live gesture trigger.
    if (fWebCapture) {
      fDriver->fConsole.println("GESTURE: web capture end via stick click (\"" + String(fGestureBuffer) + "\")");
      fCaptureDone = true;
      fWebCapture = false;
    } else {
      fDriver->processGesture(fGestureBuffer);
    }
    return;
  } else if (fGestureTimeOut < millis()) {
    DEBUG_PRINTLN("GESTURE TIMEOUT");
    // overshoot = how far past the deadline this check actually landed.
    // Small (roughly one animate() cycle) means a genuine idle timeout.
    // Large means something blocked the main loop for a while mid-draw --
    // the desync symptom this is here to confirm or rule out.
    fDriver->fConsole.println("GESTURE: timeout (had \"" + String(fGestureBuffer) +
                              "\", overshoot " + String(millis() - fGestureTimeOut) + "ms)");
    fDriver->enableDomeController();
    resetGestureState();
    fGestureCollect = false;
    // A web-initiated capture that idles out still needs to unblock the
    // browser's status poll -- the result reads back empty, which the web UI
    // treats as "timed out, try again" (see include/xbee_remote.h).
    if (fWebCapture) {
      fCaptureDone = true;
      fWebCapture = false;
    }
  } else {
    if (tapA)
      addGesture('A');
    if (tapB)
      addGesture('B');
    if (tapC)
      addGesture('C');
    if (tapD)
      addGesture('D');
    if (!fGestureAxis) {
      if (abs(stickX) > 50 &&
          abs(stickY) > 50) {
        // Diagonal
        if (stickX < 0)
          fGestureAxis = (stickY < 0) ? '1' : '7';
        else
          fGestureAxis = (stickY < 0) ? '3' : '9';
        addGesture(fGestureAxis);
        fGestureMinAbsLx = abs(stickX);
        fGestureMinAbsLy = abs(stickY);
      } else if (abs(stickX) > 100) {
        // Horizontal
        fGestureAxis = (stickX < 0) ? '4' : '6';
        addGesture(fGestureAxis);
        fGestureMinAbsLx = abs(stickX);
        fGestureMinAbsLy = abs(stickY);
      } else if (abs(stickY) > 100) {
        // Vertical
        fGestureAxis = (stickY < 0) ? '2' : '8';
        addGesture(fGestureAxis);
        fGestureMinAbsLx = abs(stickX);
        fGestureMinAbsLy = abs(stickY);
      }
    }
    if (fGestureAxis) {
      // Track the closest approach to center seen while waiting to close out
      // this stroke -- diagnostic only, read by the "ended mid-stroke" log
      // line above if a recenter is never actually observed.
      int absLx = abs(stickX);
      int absLy = abs(stickY);
      if (absLx < fGestureMinAbsLx) fGestureMinAbsLx = absLx;
      if (absLy < fGestureMinAbsLy) fGestureMinAbsLy = absLy;
      if (absLx < GESTURE_CENTER_DEADZONE && absLy < GESTURE_CENTER_DEADZONE) {
        addGesture('5');
        fGestureAxis = 0;
      }
    }
  }
}

// Starts a capture session driven by the web UI (POST
// /api/gesture/capture/start) rather than a physical L3 press. Mirrors the
// L3-start branch above so the two entry points behave identically once
// collection is under way. Fails if a capture -- physical or web -- is
// already in progress, so a stray click can't stomp an in-flight one.
bool DomeController::beginWebCapture() {
  if (fGestureCollect) return false;
  fDriver->fConsole.println("GESTURE: web capture start");
  fDriver->disableDomeController();
  fGestureCollect = true;
  fWebCapture = true;
  fCaptureDone = false;
  resetGestureState();
  fGestureTimeOut = millis() + fDriver->params.gesturetimeout;
  return true;
}

// Ends a web-initiated capture early (the web UI's "Done" button) -- the
// same finalize sequence as the L3-end branch in notify(), but reachable
// directly from a REST handler rather than waiting on a controller event.
bool DomeController::stopWebCapture() {
  if (!fGestureCollect || !fWebCapture) return false;
  trimTrailingCenter();
  fDriver->enableDomeController();
  fGestureCollect = false;
  fGestureAxis = 0;
  fDriver->fConsole.println("GESTURE: web capture end via Done (\"" + String(fGestureBuffer) + "\")");
  fCaptureDone = true;
  fWebCapture = false;
  return true;
}

void DomeController::onConnect() {
  DEBUG_PRINTLN("Dome Stick Connected");
  fDriver->enableDomeController();
}

void DomeController::onDisconnect() {
  DEBUG_PRINTLN("Dome Stick Disconnected");
  // A capture in progress when the remote drops can't ever reach L3-up or
  // the web "Done" button -- without this, the dome would stay disabled
  // (see fDriver->disableDomeController() above) and a web capture's status
  // poll would hang forever waiting for fCaptureDone. The 2s idle timeout
  // would eventually clear fGestureCollect on its own, but not the web
  // capture flags, and not the dome-disable until it did.
  if (fGestureCollect) {
    fDriver->fConsole.println("GESTURE: aborted (remote disconnected)");
    resetGestureState();
    fGestureCollect = false;
    fWebCapture = false;
    fCaptureDone = false;
  }
  // Clear alt state if the alt button is on this controller (not for Snips,
  // whose buttons SnipsRemote tracks -- see pocket_remote_buttons.h).
  int altbtn = fDriver->params.altbtn;
  if (pocketRemoteOwnsButton(snipsActive(fDriver), altbtn, 6, 9))
    fDriver->setAltHeld(AltSource::XBeeDome, false);
  int muteBtn = fDriver->params.mutebutton;
  if (pocketRemoteOwnsButton(snipsActive(fDriver), muteBtn, 6, 9))
    fDriver->resetMutePressTimer();
#if DOME_DRIVE == DOME_DRIVE_ROBOCLAW
  if (fAltEngagedAbsStick) {
    fDriver->fDomeDrive->disableAbsoluteStickMode();
    fAltEngagedAbsStick = false;
  }
  // As in notify(): random mode doesn't read the joystick, so the remote
  // dropping for good (past the failsafe timeout) isn't unsafe for it either
  // -- leave it wandering rather than stopping the dome until the remote
  // reconnects (issue #162).
  if (fDriver->fDomeDrive->isRandomMode())
    return;
#endif
  fDriver->disableDomeController();
}
