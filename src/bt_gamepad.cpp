#include "bt_gamepad.h"
#include "controller.h"
#include "pocket_remote_buttons.h"
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEClient.h>
#include <BLERemoteService.h>
#include <BLERemoteCharacteristic.h>
#include <BLEAdvertisedDevice.h>

// HID service / characteristic UUIDs (Bluetooth SIG assigned)
static BLEUUID HID_SERVICE_UUID((uint16_t)0x1812);
static BLEUUID HID_REPORT_UUID((uint16_t)0x2A4D);

// Singleton pointer used in static callbacks.
static BTGamepad* sInstance = nullptr;

// ---- BLE Advertised-Device callback ----------------------------------------

class ScanCallbacks : public BLEAdvertisedDeviceCallbacks {
    void onResult(BLEAdvertisedDevice dev) override {
        if (!sInstance) return;
        bool isHID = dev.haveServiceUUID() && dev.isAdvertisingService(HID_SERVICE_UUID);
        if (!isHID) return;

        const char* addr = dev.getAddress().toString().c_str();
        const char* name = dev.haveName() ? dev.getName().c_str() : "";
        int rssi = dev.getRSSI();

        sInstance->_onScanResult(addr, name, rssi);

        // If we want this specific device or any HID device, stop and connect.
        const char* target = sInstance->connectedAddr()[0] == '\0'
                                 ? nullptr
                                 : sInstance->connectedAddr();
        bool matches = !target || strcasecmp(addr, target) == 0;
        // (we actually compare fTargetAddr — use the public accessor on a future
        //  refactor; for now let animate() decide after scan.)
    }
};

static ScanCallbacks sScanCallbacks;

// ---- BLE Client callback ---------------------------------------------------

class ClientCallbacks : public BLEClientCallbacks {
    void onConnect(BLEClient*) override {}
    void onDisconnect(BLEClient*) override {
        if (sInstance) sInstance->_onDisconnected();
    }
};

static ClientCallbacks sClientCallbacks;

// ---- HID Report notification callback --------------------------------------

static void notifyCallback(BLERemoteCharacteristic*, uint8_t* data, size_t len, bool) {
    if (sInstance) sInstance->_onReport(data, len);
}

// ---- BTGamepad implementation ----------------------------------------------

BTGamepad gBTGamepad;

BTGamepad::BTGamepad() :
    fScanning(false),
    fScanDone(false),
    fDoConnect(false),
    fConnecting(false),
    fScanResultCount(0),
    fDriver(nullptr)
{
    fTargetAddr[0]    = '\0';
    fConnectedAddr[0] = '\0';
}

void BTGamepad::setTargetAddr(const char* addr)
{
    strncpy(fTargetAddr, addr ? addr : "", sizeof(fTargetAddr) - 1);
    fTargetAddr[sizeof(fTargetAddr) - 1] = '\0';
}

void BTGamepad::setup()
{
    // Idempotent: may be called again if the controller is re-enabled at
    // runtime without a reboot.
    if (sInstance == this) return;
    sInstance = this;
    BLEDevice::init("Amidala");
}

void BTGamepad::startScan()
{
    if (fScanning) return;
    fScanDone        = false;
    fScanResultCount = 0;
    fScanning        = true;

    BLEScan* scan = BLEDevice::getScan();
    scan->setAdvertisedDeviceCallbacks(&sScanCallbacks, false);
    scan->setActiveScan(true);
    scan->setInterval(100);
    scan->setWindow(99);
    // Async 5-second scan; completion triggers _onScanDone via lambda.
    scan->start(5, [](BLEScanResults) {
        if (sInstance) sInstance->_onScanDone();
    }, false);
}

void BTGamepad::requestPairing()
{
    fScanPolicy.beginPairing(millis());
    startScan();
}

void BTGamepad::pairWith(const char* addr)
{
    setTargetAddr(addr);
    fDoConnect = true;
    fScanDone  = false;
    fScanning  = false;
    fScanPolicy.onPaired(); // reset backoff so animate() retries promptly
}

void BTGamepad::forget()
{
    fTargetAddr[0] = '\0';
    fScanPolicy.reset();
}

void BTGamepad::disable()
{
    if (fScanning) {
        BLEDevice::getScan()->stop();
        fScanning = false;
    }
    fConnectedAddr[0] = '\0';
    fConnecting = false;
    fDoConnect  = false;
    fScanPolicy.reset();
    onDisconnect(); // clears fConnected so isConnected() is false immediately
}

void BTGamepad::animate()
{
    if (fConnected) return;
    uint32_t now = millis();

    if (fScanPolicy.isPairing()) {
        // Explicit, user-requested discovery -- bounded by a timeout so we
        // never scan for "any" device indefinitely.
        if (!fScanPolicy.pairingActive(now)) return;
        if (!fScanning) startScan();
        return;
    }

    // Never scan automatically for an unspecified device -- only try to
    // reconnect to an already-paired target, and back off if it can't be
    // found (e.g. powered off or dead battery) so we don't keep the BLE
    // radio busy indefinitely.
    if (fTargetAddr[0] == '\0' || fConnecting) return;
    if (!fScanPolicy.reconnectDue(now)) return;

    _attemptConnect();
    if (!fConnected) fScanPolicy.onReconnectFailed();
}

void BTGamepad::_attemptConnect()
{
    // Defensive only -- animate() never reaches here without a target.
    if (fTargetAddr[0] == '\0') return;

    fConnecting = true;
    BLEAddress bleAddr(fTargetAddr);
    BLEClient* client = BLEDevice::createClient();
    client->setClientCallbacks(&sClientCallbacks);

    if (!client->connect(bleAddr)) {
        client->disconnect();
        fConnecting = false;
        return;
    }
    client->setMTU(517);

    BLERemoteService* hid = client->getService(HID_SERVICE_UUID);
    if (!hid) {
        client->disconnect();
        fConnecting = false;
        return;
    }

    // Subscribe to all HID Report characteristics (there can be multiple).
    bool gotOne = false;
    auto* chars = hid->getCharacteristics();
    for (auto& [uuid, ch] : *chars) {
        if (ch->getUUID().equals(HID_REPORT_UUID) && ch->canNotify()) {
            ch->registerForNotify(notifyCallback);
            gotOne = true;
        }
    }

    if (!gotOne) {
        client->disconnect();
        fConnecting = false;
        return;
    }

    _onConnected(fTargetAddr);
    fConnecting = false;
}

// Called from BLE task.
void BTGamepad::_onConnected(const char* addr)
{
    strncpy(fConnectedAddr, addr ? addr : "", sizeof(fConnectedAddr) - 1);
    fConnectedAddr[sizeof(fConnectedAddr) - 1] = '\0';
    fConnected = true;
    fScanPolicy.onPaired(); // reset backoff/pairing state on any successful connect
    onConnect();
    notify();
}

void BTGamepad::_onDisconnected()
{
    fConnectedAddr[0] = '\0';
    fConnected = false;
    // Drop this gamepad's alt hold so a disconnect mid-hold can't leave alt
    // stuck on (see alt_hold.h).
    if (fDriver) fDriver->setAltHeld(AltSource::BTGamepad, false);
    onDisconnect();
}

void BTGamepad::_onScanResult(const char* addr, const char* name, int rssi)
{
    if (fScanResultCount >= BT_SCAN_MAX_RESULTS) return;
    BTScanResult& r = fScanResults[fScanResultCount++];
    strncpy(r.addr, addr, sizeof(r.addr) - 1);
    r.addr[sizeof(r.addr) - 1] = '\0';
    strncpy(r.name, name, sizeof(r.name) - 1);
    r.name[sizeof(r.name) - 1] = '\0';
    r.rssi = rssi;

    // Only auto-select an unspecified device while an explicit pairing
    // request is active (see requestPairing()) -- a reconnect-only scan for
    // a known target never gets here with an empty fTargetAddr.
    if (fScanPolicy.isPairing() &&
        (fTargetAddr[0] == '\0' || strcasecmp(addr, fTargetAddr) == 0)) {
        setTargetAddr(addr);
        BLEDevice::getScan()->stop();
        fDoConnect = true;
    }
}

void BTGamepad::_onScanDone()
{
    fScanning = false;
    fScanDone = true;
    if (fDoConnect) {
        fDoConnect = false;
        _attemptConnect();
    }
}

// Parse a raw HID input report into JoystickController state.
//
// A single standard mapping cannot cover every BLE gamepad — HID report
// descriptors vary per device.  We implement the layout used by most common
// BLE HID gamepads (Nintendo Switch Pro, 8BitDo, many USB-BLE adapters, and
// the "Generic Gamepad" profile):
//
//   Byte 0:  buttons 0–7  (bit 0 = A/Cross, 1 = B/Circle, 2 = X/Square, 3 = Y/Triangle,
//                           4 = LB/L1, 5 = RB/R1, 6 = Select/Share, 7 = Start/Options)
//   Byte 1:  buttons 8–15 (bit 0 = L3, 1 = R3, 2 = Home/PS)
//   Byte 2:  hat switch   (0=N,1=NE,2=E,3=SE,4=S,5=SW,6=W,7=NW, 8=center)
//   Byte 3:  LX  0–255
//   Byte 4:  LY  0–255
//   Byte 5:  RX  0–255
//   Byte 6:  RY  0–255
//   Byte 7:  LT/L2  0–255
//   Byte 8:  RT/R2  0–255
//
// Xbox Series BLE uses 16-bit axis values (little-endian) in a different
// layout.  We detect it by report length and adjust accordingly.
void BTGamepad::_parseReport(const uint8_t* d, size_t len)
{
    // Snapshot before mutating state -- _dispatchButtons() diffs against this
    // to find button-up/long-press transitions, same as XBeePocketRemote::
    // update() (xbee_remote.h) does for the XBee-fed drive/dome sticks.
    State prev = state;

    // Some devices prepend a 1-byte report ID — skip it if len is 16 and
    // first byte is 0x01 (most common report ID).
    size_t off = 0;
    if (len >= 10 && d[0] == 0x01) off = 1;

    if (len - off >= 9) {
        // Standard generic gamepad layout.
        uint8_t b0 = d[off + 0];
        uint8_t b1 = d[off + 1];
        uint8_t hat = d[off + 2];
        int8_t lx = (int8_t)((int)d[off + 3] - 128);
        int8_t ly = (int8_t)((int)d[off + 4] - 128);
        int8_t rx = (int8_t)((int)d[off + 5] - 128);
        int8_t ry = (int8_t)((int)d[off + 6] - 128);
        uint8_t lt = d[off + 7];
        uint8_t rt = d[off + 8];

        state.analog.stick.lx = lx;
        state.analog.stick.ly = ly;
        state.analog.stick.rx = rx;
        state.analog.stick.ry = ry;
        state.analog.button.l2 = lt;
        state.analog.button.r2 = rt;

        state.button.cross    = (b0 >> 0) & 1;  // A / ×
        state.button.circle   = (b0 >> 1) & 1;  // B / ○
        state.button.square   = (b0 >> 2) & 1;  // X / □
        state.button.triangle = (b0 >> 3) & 1;  // Y / △
        state.button.l1       = (b0 >> 4) & 1;
        state.button.r1       = (b0 >> 5) & 1;
        state.button.select   = (b0 >> 6) & 1;
        state.button.start    = (b0 >> 7) & 1;
        state.button.l3       = (b1 >> 0) & 1;
        state.button.r3       = (b1 >> 1) & 1;
        state.button.ps       = (b1 >> 2) & 1;

        // Hat to d-pad
        state.button.up    = (hat == 0 || hat == 1 || hat == 7);
        state.button.right = (hat == 1 || hat == 2 || hat == 3);
        state.button.down  = (hat == 3 || hat == 4 || hat == 5);
        state.button.left  = (hat == 5 || hat == 6 || hat == 7);

        _dispatchButtons(prev);
        notify();
    } else if (len - off >= 14) {
        // Xbox Series BLE: 16-bit axes (little-endian), different byte layout.
        // Buttons at bytes 14–15, axes at 2–9, triggers at 10–13.
        uint16_t lx16 = (uint16_t)d[off+2] | ((uint16_t)d[off+3] << 8);
        uint16_t ly16 = (uint16_t)d[off+4] | ((uint16_t)d[off+5] << 8);
        uint16_t rx16 = (uint16_t)d[off+6] | ((uint16_t)d[off+7] << 8);
        uint16_t ry16 = (uint16_t)d[off+8] | ((uint16_t)d[off+9] << 8);
        uint16_t lt16 = (uint16_t)d[off+10] | ((uint16_t)d[off+11] << 8);
        uint16_t rt16 = (uint16_t)d[off+12] | ((uint16_t)d[off+13] << 8);

        state.analog.stick.lx = (int8_t)((int)(lx16 >> 8) - 128);
        state.analog.stick.ly = (int8_t)((int)(ly16 >> 8) - 128);
        state.analog.stick.rx = (int8_t)((int)(rx16 >> 8) - 128);
        state.analog.stick.ry = (int8_t)((int)(ry16 >> 8) - 128);
        state.analog.button.l2 = (uint8_t)(lt16 >> 2); // 10-bit → 8-bit
        state.analog.button.r2 = (uint8_t)(rt16 >> 2);

        if (len - off >= 16) {
            uint8_t b = d[off + 14];
            state.button.cross    = (b >> 4) & 1; // A
            state.button.circle   = (b >> 5) & 1; // B
            state.button.square   = (b >> 6) & 1; // X
            state.button.triangle = (b >> 7) & 1; // Y
            uint8_t b2 = d[off + 15];
            state.button.l1     = (b2 >> 0) & 1;
            state.button.r1     = (b2 >> 1) & 1;
            state.button.select = (b2 >> 2) & 1;
            state.button.start  = (b2 >> 3) & 1;
            state.button.l3     = (b2 >> 4) & 1;
            state.button.r3     = (b2 >> 5) & 1;
            uint8_t hat = d[off + 0] & 0xF;
            state.button.up    = (hat == 1);
            state.button.right = (hat == 3);
            state.button.down  = (hat == 5);
            state.button.left  = (hat == 7);
        }
        _dispatchButtons(prev);
        notify();
    }
}

// Dispatch face buttons + L3 (triangle/circle/cross/square/l3) through
// AmidalaController's drive-side button slots 1-5, and bumpers/triggers
// (l1/l2/r1/r2) through slots 10-13, mirroring
// XBeePocketRemote::update()'s CHECK_BUTTON_UP/CHECK_BUTTON_LONGPRESS diffing
// (include/xbee_remote.h) and DriveController::notify()'s DISPATCH_BUTTON/
// DISPATCH_LONG dispatch (src/drive_controllers.cpp) -- same slot numbers,
// same alt/mute button config, so B[]/LB[]/AB[]/DB[]/altbtn/mutebutton apply
// identically regardless of which physical controller triggers them.
// Triggers have no digital press bit on this HID report -- l2/r2 are
// "pressed" once their analog travel crosses kTriggerPressThreshold.
//
// R3 (right stick click, the dome-side stick) is not a configurable button
// at all -- it feeds DomeController::feedGestureInput() directly, exactly
// like a physical dome remote's own reserved gesture-trigger stick click.
//
// Reserved dome-stick slots 6-9, D-pad, and Start/Select/PS are
// intentionally not handled here (see the class comment in bt_gamepad.h).
void BTGamepad::_dispatchButtons(const State& prev)
{
    if (!fDriver) return;
    // Its buttons use XBee numbering, which means other buttons under Snips
    // (see pocket_remote_buttons.h). The sticks still work as a guest.
    if (!btGamepadOwnsButtons(fDriver->params.controllertype == CONTROLLER_TYPE_SNIPS)) return;

    bool down_triangle = !prev.button.triangle && state.button.triangle;
    bool down_circle   = !prev.button.circle   && state.button.circle;
    bool down_cross    = !prev.button.cross    && state.button.cross;
    bool down_square   = !prev.button.square   && state.button.square;
    bool down_l3       = !prev.button.l3       && state.button.l3;
    bool down_l1       = !prev.button.l1       && state.button.l1;
    bool down_r1       = !prev.button.r1       && state.button.r1;

    bool up_triangle = prev.button.triangle && !state.button.triangle;
    bool up_circle   = prev.button.circle   && !state.button.circle;
    bool up_cross    = prev.button.cross    && !state.button.cross;
    bool up_square   = prev.button.square   && !state.button.square;
    bool up_l3       = prev.button.l3       && !state.button.l3;
    bool up_l1       = prev.button.l1       && !state.button.l1;
    bool up_r1       = prev.button.r1       && !state.button.r1;
    bool up_r3       = prev.button.r3       && !state.button.r3;

    bool heldL2 = state.analog.button.l2 >= kTriggerPressThreshold;
    bool heldR2 = state.analog.button.r2 >= kTriggerPressThreshold;
    bool prevHeldL2 = prev.analog.button.l2 >= kTriggerPressThreshold;
    bool prevHeldR2 = prev.analog.button.r2 >= kTriggerPressThreshold;
    bool down_l2 = !prevHeldL2 && heldL2;
    bool down_r2 = !prevHeldR2 && heldR2;
    bool up_l2   = prevHeldL2 && !heldL2;
    bool up_r2   = prevHeldR2 && !heldR2;

    // update() returns the (possibly long-press-suppressed) `up` by value
    // rather than mutating a bool& -- see button_dispatch.h -- so overwrite
    // the up_* locals from the result the same way the old in-place mutation
    // did, since the mute-button check below relies on suppression too.
    uint32_t now = millis();
    auto rTriangle = fLongPress.triangle.update(down_triangle, up_triangle, state.button.triangle, now, DEFAULT_LONG_PRESS_MS);
    auto rCircle   = fLongPress.circle.update(down_circle,   up_circle,   state.button.circle,   now, DEFAULT_LONG_PRESS_MS);
    auto rCross    = fLongPress.cross.update(down_cross,    up_cross,    state.button.cross,    now, DEFAULT_LONG_PRESS_MS);
    auto rSquare   = fLongPress.square.update(down_square,   up_square,   state.button.square,   now, DEFAULT_LONG_PRESS_MS);
    auto rL3       = fLongPress.l3.update(down_l3,       up_l3,       state.button.l3,       now, DEFAULT_LONG_PRESS_MS);
    auto rL1       = fLongPress.l1.update(down_l1,       up_l1,       state.button.l1,       now, DEFAULT_LONG_PRESS_MS);
    auto rR1       = fLongPress.r1.update(down_r1,       up_r1,       state.button.r1,       now, DEFAULT_LONG_PRESS_MS);
    auto rL2       = fLongPress.l2.update(down_l2,       up_l2,       heldL2,                now, DEFAULT_LONG_PRESS_MS);
    auto rR2       = fLongPress.r2.update(down_r2,       up_r2,       heldR2,                now, DEFAULT_LONG_PRESS_MS);
    up_triangle = rTriangle.up; bool long_triangle = rTriangle.longUp;
    up_circle   = rCircle.up;   bool long_circle   = rCircle.longUp;
    up_cross    = rCross.up;    bool long_cross    = rCross.longUp;
    up_square   = rSquare.up;   bool long_square   = rSquare.longUp;
    up_l3       = rL3.up;       bool long_l3       = rL3.longUp;
    up_l1       = rL1.up;       bool long_l1       = rL1.longUp;
    up_r1       = rR1.up;       bool long_r1       = rR1.longUp;
    up_l2       = rL2.up;       bool long_l2       = rL2.longUp;
    up_r2       = rR2.up;       bool long_r2       = rR2.longUp;

    int altbtn = fDriver->params.altbtn;
    if (altbtn >= 1 && altbtn <= 5) {
        bool held = (altbtn == 1) ? state.button.triangle :
                    (altbtn == 2) ? state.button.circle   :
                    (altbtn == 3) ? state.button.cross    :
                    (altbtn == 4) ? state.button.square   : state.button.l3;
        fDriver->setAltHeld(AltSource::BTGamepad, held);
    } else if (altbtn >= 10 && altbtn <= 13) {
        bool held = (altbtn == 10) ? state.button.l1 :
                    (altbtn == 11) ? heldL2           :
                    (altbtn == 12) ? state.button.r1  : heldR2;
        fDriver->setAltHeld(AltSource::BTGamepad, held);
    }
    bool altHeld = fDriver->isAltHeld();

#define BT_DISPATCH(name, num) \
    dispatchButtonPress(*fDriver, num, up_##name, long_##name, altbtn, altHeld);

    BT_DISPATCH(triangle, 1)
    BT_DISPATCH(circle,   2)
    BT_DISPATCH(cross,    3)
    BT_DISPATCH(square,   4)
    BT_DISPATCH(l3,       5)
    BT_DISPATCH(l1,       10)
    BT_DISPATCH(l2,       11)
    BT_DISPATCH(r1,       12)
    BT_DISPATCH(r2,       13)
#undef BT_DISPATCH

    int muteBtn = fDriver->params.mutebutton;
    if (muteBtn >= 1 && muteBtn <= 5) {
        bool muteUp = (muteBtn == 1) ? up_triangle : (muteBtn == 2) ? up_circle :
                      (muteBtn == 3) ? up_cross    : (muteBtn == 4) ? up_square : up_l3;
        if (muteUp) fDriver->noteMuteBtnUp();
    } else if (muteBtn >= 10 && muteBtn <= 13) {
        bool muteUp = (muteBtn == 10) ? up_l1 : (muteBtn == 11) ? up_l2 :
                      (muteBtn == 12) ? up_r1 : up_r2;
        if (muteUp) fDriver->noteMuteBtnUp();
    }

    // R3 (dome-side stick click) is not a configurable button -- it drives
    // gesture drawing directly, exactly like a physical dome remote's own
    // reserved stick click. Safe to call unconditionally every tick (see
    // feedGestureInput()'s own doc comment); no face-button taps folded in
    // since BT has no separate dome-side face-button set to redirect.
    fDriver->fDomeStick.feedGestureInput(up_r3, state.analog.stick.rx, state.analog.stick.ry,
                                          false, false, false, false);
}

void BTGamepad::_onReport(const uint8_t* data, size_t len)
{
    _parseReport(data, len);
}
