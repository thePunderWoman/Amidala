#!/usr/bin/env python3
"""Local development server for the Amidala web UI.

Serves files from web/ and mocks the firmware REST API so you can preview
and iterate on the UI without flashing to hardware.

Usage:
    python3 scripts/web_dev.py          # mock a V1 board
    python3 scripts/web_dev.py --v2     # mock a V2 / V2 Lite board
Then open http://localhost:8080 in your browser.
"""

import json
import os
import re
import sys
from http.server import HTTPServer, SimpleHTTPRequestHandler
from urllib.parse import urlparse, parse_qs

_HERE        = os.path.dirname(os.path.abspath(__file__))
_PROJECT_DIR = os.path.dirname(_HERE)
_WEB_DIR     = os.path.join(_PROJECT_DIR, "web")
_PORT        = 8080

# Per-board pin pools -- mirror pin_assignment.h (kAssignablePins,
# kAssignablePinLabels, kAssignablePinRoles) and params.h's defaultPinRoles()
# (RoboClaw dome build), and board.h's MAIN_SERIAL_LABEL / version.h's BOARD_REV.
_ANY = ["dout", "analog", "ppm", "servo", "hall"]
_SERVO_HDR = ["dout", "ppm", "servo"]
_BOARDS = {
    "v1": {
        "assignablePins": [1, 2, 3, 4, 5, 6, 39, 40, 41, 42, 47],
        "pinLabels": ["Analog A1", "Analog A2", "Servo 1", "Servo 2", "Servo 3", "Servo 4",
                      "Digital D1", "Digital D2", "Digital D3", "Digital D4", "PPMIN"],
        "pinAllowedRoles": [_ANY] * 6 + [[r for r in _ANY if r != "analog"]] * 5,
        "pinRoles": ["analog", "analog", "servo", "servo", "servo", "servo",
                     "dout", "hall", "dout", "dout", "ppm"],
        "mainSerialLabel": "Serial 0",
        "board_rev": "1.2",
    },
    "v2": {
        "assignablePins": [2, 1, 7, 15, 6, 5, 4, 14],
        "pinLabels": ["Servo 1", "Servo 2", "Servo 3", "Servo 4",
                      "GP 1", "GP 2", "GP 3 / PPM", "Hall"],
        "pinAllowedRoles": [_SERVO_HDR] * 4 + [_ANY] * 3 + [["dout", "hall"]],
        "pinRoles": ["servo", "servo", "servo", "servo", "dout", "dout", "ppm", "hall"],
        "mainSerialLabel": "Serial 3",
        "board_rev": "2.0",
    },
}
_BOARD = _BOARDS["v2" if "--v2" in sys.argv[1:] else "v1"]

# Hex-string config keys ("4A", "00000000") that must never be coerced to int
# by the generic /api/config save fallback below -- an all-digit hex value
# like "00" or "42" would otherwise parse as a base-10 int and come back from
# a later GET /api/config without its leading zero / hex meaning intact.
_HEX_KEYS = {"xbr", "xbl", "wcboct2", "wcboct3"}


# ---------------------------------------------------------------------------
# example_config.txt parser
# Mirrors the firmware's processConfig() so the dev server shows real data.
# ---------------------------------------------------------------------------

def _parse_action(parts, offset=0):
    """Parse Action[,Arg1[,Arg2]] from a list of string parts starting at offset."""
    t = int(parts[offset]) if offset < len(parts) else 0
    x = int(parts[offset + 1]) if offset + 1 < len(parts) else 0
    y = int(parts[offset + 2]) if offset + 2 < len(parts) else 0
    act = {"t": t}
    if x: act["x"] = x
    if y: act["y"] = y
    return act


def _unused_binding():
    return {"u": 0, "s": 0, "src": 0, "t": 0, "a": 0, "min": 0, "max": 100, "inv": 0}


def _parse_binding(csv):
    """Parse "side,source,target,arg,min,max,invert" like SnipsBindings::parseBinding()."""
    try:
        s, src, t, a, lo, hi, inv = [int(x) for x in csv.split(",")[:7]]
    except ValueError:
        return None
    return {"u": 1, "s": s, "src": src, "t": t, "a": a, "min": lo, "max": hi, "inv": 1 if inv else 0}


def _make_button():
    return {"p": {"t": 0}, "l": {"t": 0}, "a": {"t": 0}}


def _derive_pin_lists(cfg):
    """Recompute doutPins/analogPins from pinRoles+assignablePins (issue #133) --
    mirrors web_api.h's buildFullConfigJson(), called after any pinRoles change."""
    cfg["doutPins"] = [pin for pin, role in zip(cfg["assignablePins"], cfg["pinRoles"]) if role == "dout"]
    cfg["analogPins"] = [pin for pin, role in zip(cfg["assignablePins"], cfg["pinRoles"]) if role == "analog"]


def parse_example_config(path):
    """Read path and return a _config dict matching buildFullConfigJson()."""
    # Firmware defaults
    cfg = {
        "volume":        50,
        "startup":       "n",
        "rndon":         "n",
        "mindelay":      60,
        "maxdelay":      120,
        "ackon":         "n",
        "goslow":        "n",
        "mix12":         "n",
        "auto":          "n",
        "serialbaud":    9600,
        "serialdelim":   58,
        "serialeol":     13,
        "myi2c":         0,
        "wifion":        "y",
        "wifissid":      "amidala",
        "wifipassword":  "Astromech",
        "wifichannel":   1,
        "controllertype": 0,  # CONTROLLER_TYPE_XBEE
        "xbr":           "00000000",
        "xbl":           "00000000",
        "audiohw":       "hcr",
        "volumeChA":     50,
        "volumeChB":     50,
        "volumewheel":   0,
        "altvolumewheel":0,
        "snipsvolumestep":   5,
        "snipsthrottlestep": 10,
        "drivespeedpct":     100,
        "drivespeedcur":     70,
        "startupem":     0,
        "startuplvl":    0,
        "ackem":         0,
        "acklvl":        0,
        "rcchn":         6,
        "rcd":           30,
        "rcj":           5,
        "fst":           1000,
        "rvrmin":        0,
        "rvrmax":        1023,
        "rvlmin":        0,
        "rvlmax":        1023,
        "j1adjv":        0,
        "j1adjh":        0,
        "domespeed":     80,
        "domespeedhome": 50,
        "domespeedseek": 50,
        "domespeedmin":  10,
        "domedecelzone": 20,
        "domehome":      0,
        "domeflip":      "n",
        "domeimu":       "n",
        "domech6":       "n",
        "domeseekl":     90,
        "domeseekr":     90,
        "domefudge":     5,
        "domercaddr":    128,
        "domercchan":    1,
        "domercqpps":    1000,
        "domefront":     0,
        "domestall":     2000,
        "minpulse":      1000,
        "maxpulse":      2000,
        "domehw":        "roboclaw",
        "drivehw":       "roboteq-pwm",
        # Reassignable dome/drive serial ports (issue #147) -- mirrors
        # params.h's defaultSerialPorts(): RoboClaw dome defaults to Serial1,
        # driveSerialPort still gets a deterministic (if inert, since
        # roboteq-pwm needs no serial port) default of Serial2.
        "domeserialport":  "serial1",
        "driveserialport": "serial2",
        # Reassignable GPIO pin roles (issue #133) -- the board's pool
        # (_BOARDS above). assignablePins/pinLabels/pinAllowedRoles are fixed,
        # not config.txt-driven; pinRoles is the role (same order/indexing)
        # currently assigned to each -- doutPins/analogPins are derived from
        # it below (_derive_pin_lists()).
        "assignablePins": list(_BOARD["assignablePins"]),
        "pinLabels": list(_BOARD["pinLabels"]),
        "pinAllowedRoles": [list(a) for a in _BOARD["pinAllowedRoles"]],
        "pinRoles": list(_BOARD["pinRoles"]),
        "mainSerialLabel": _BOARD["mainSerialLabel"],
        "doutPins": [],
        "analogPins": [],
        "altbtn":        0,
        "mutebutton":    0,
        "altdomestick":  0,
        "sbs":         [],
        "servos":      [],
        "sstr":        [],
        "sstr_favs":   [],  # list of 1-based sstr indices that are favorites
        "sstr_hidden": [],  # list of 1-based sstr indices hidden from Droid Control
        "sstr_util":   [],  # list of 1-based sstr indices never shown on Snips as sequences
        # Snips analog bindings (include/snips_bindings.h), one per slot.
        "snips_bindings": [_unused_binding() for _ in range(6)],
        "sstr_cats":   [],  # list of {name, idx: [...]} category objects
        "estop_cmds":  [],
        "resume_cmds": [],
        "btcontrolleron": "n",
        "btaddr":      "",
        "wcbenable":     "n",
        "wcboct2":       "00",
        "wcboct3":       "00",
        "wcbpassword":   "",
        "wcbquantity":   0,
        "wcbid":         0,
        "outboundserial":0,
        "hcrlink":       0,
        "debugmode":     "n",
        # MAX_BUTTONS (issue #204): storage is always sized for Snips's 24
        # buttons (12 per controller, including the 4 stateful step
        # buttons) regardless of controllertype, matching params.h/
        # getButtonCount() -- switching controllertype only changes which
        # slots the web UI surfaces, never how many exist.
        "buttons":  [_make_button() for _ in range(30)],
        "gestures": [],
        "gadgets_cfg": [{"type": 0, "sstr": []} for _ in range(7)],
        "sstr_user_cnt": 0,
        "periscope_seqs": {},  # slot_num -> {name, seq}
    }

    # Simple scalar keys that map directly
    _int_keys  = {"volume", "mindelay", "maxdelay", "serialbaud", "serialdelim",
                  "serialeol", "myi2c", "rcchn", "rcd", "rcj", "fst",
                  "rvrmin", "rvrmax", "rvlmin", "rvlmax", "j1adjv", "j1adjh",
                  "domespeed", "domespeedhome", "domespeedseek", "domespeedmin",
                  "domedecelzone", "domehome", "domeseekl", "domeseekr",
                  "domefudge", "domercaddr", "domercchan", "domercqpps",
                  "domefront", "domestall", "minpulse", "maxpulse",
                  "altbtn", "mutebutton", "altdomestick",
                  "startupem", "startuplvl", "ackem", "acklvl",
                  "volumeChA", "volumeChB", "volumewheel", "altvolumewheel",
                  "snipsvolumestep", "snipsthrottlestep", "drivespeedpct",
                  "wcbquantity", "wcbid", "outboundserial", "hcrlink", "wifichannel"}
    _str_keys  = {"startup", "rndon", "ackon", "goslow", "mix12", "auto",
                  "wifion", "wifissid", "wifipassword", "xbr", "xbl",
                  "audiohw", "domeflip", "domeimu", "domech6",
                  "btcontrolleron", "btaddr", "wcbenable", "wcbpassword",
                  "wcboct2", "wcboct3", "debugmode"}

    try:
        with open(path, encoding="utf-8", errors="replace") as f:
            lines = f.readlines()
    except FileNotFoundError:
        print(f"  [web_dev] Warning: {path} not found — using default config")
        return cfg

    for raw in lines:
        line = raw.strip()
        if not line or line.startswith("#") or line.startswith("//"):
            continue
        if "=" not in line:
            continue
        key, _, val = line.partition("=")
        key = key.strip()
        val = val.strip()

        if key in _int_keys:
            try:
                cfg[key] = int(val)
            except ValueError:
                pass
            continue

        # pin<N>role=<type> — GPIO role reassignment (issue #133)
        m = re.match(r"^pin(\d+)role$", key)
        if m:
            pin = int(m.group(1))
            if pin in cfg["assignablePins"]:
                cfg["pinRoles"][cfg["assignablePins"].index(pin)] = val
            continue

        if key in _str_keys:
            cfg[key] = val
            continue

        # Servo: s=N,min,max,neutral,deadzone,trim,speed,reversed
        if key == "s":
            p = val.split(",")
            if len(p) >= 1:
                idx = int(p[0]) - 1
                while len(cfg["servos"]) <= idx:
                    cfg["servos"].append({"min": 0, "max": 180, "n": 90,
                                          "d": 4, "t": 0, "sp": 50, "r": 0})
                sv = cfg["servos"][idx]
                if len(p) > 1: sv["min"] = int(p[1])
                if len(p) > 2: sv["max"] = int(p[2])
                if len(p) > 3: sv["n"]   = int(p[3])
                if len(p) > 4: sv["d"]   = int(p[4])
                if len(p) > 5: sv["t"]   = int(p[5])
                if len(p) > 6: sv["sp"]  = int(p[6])
                if len(p) > 7: sv["r"]   = int(p[7])
            continue

        # Sound bank: sb=dir,numfiles[,r]  (r = random flag for VMusic)
        if key == "sb":
            p = val.split(",")
            if len(p) >= 2:
                cfg["sbs"].append({
                    "dir": p[0],
                    "n":   int(p[1]),
                    "r":   len(p) > 2 and p[2].strip() == "r",
                })
            continue

        # Serial string: sstr=Name|command
        if key == "sstr":
            parts = val.split("|", 1)
            name = parts[0] if len(parts) > 0 else ""
            s    = parts[1] if len(parts) > 1 else val
            cfg["sstr"].append({"n": name, "s": s})
            continue

        # Favorites: f=1,3,5
        if key == "f":
            cfg["sstr_favs"] = [int(x) for x in val.split(",") if x.strip().isdigit()]
            continue

        # Hidden: hidden=2,4
        if key == "hidden":
            cfg["sstr_hidden"] = [int(x) for x in val.split(",") if x.strip().isdigit()]
            continue

        # Snips analog binding: sbind=N,side,source,target,arg,min,max,invert
        if key == "sbind":
            b = _parse_binding(val.split(",", 1)[1]) if "," in val else None
            n = int(val.split(",", 1)[0]) if val.split(",", 1)[0].isdigit() else 0
            if b and 1 <= n <= 6:
                cfg["snips_bindings"][n - 1] = b
            continue

        # Utility: utility=1,4
        if key == "utility":
            cfg["sstr_util"] = [int(x) for x in val.split(",") if x.strip().isdigit()]
            continue

        # Category: cat=Name|1,3,5
        if key == "cat":
            pipe = val.find("|")
            if pipe >= 0:
                cat_name = val[:pipe]
                idx_list = [int(x) for x in val[pipe+1:].split(",") if x.strip().isdigit()]
                cfg["sstr_cats"].append({"name": cat_name, "idx": idx_list})
            continue

        # Safety broadcast commands: estopstr=cmd  resumestr=cmd
        if key == "estopstr" and val and len(cfg["estop_cmds"]) < 16:
            cfg["estop_cmds"].append(val)
            continue
        if key == "resumestr" and val and len(cfg["resume_cmds"]) < 16:
            cfg["resume_cmds"].append(val)
            continue

        # Button: b=N,Action[,Arg1[,Arg2]]
        if key in ("b", "lb", "ab"):
            p = val.split(",")
            if len(p) >= 2:
                btn_idx = int(p[0]) - 1
                if 0 <= btn_idx < len(cfg["buttons"]):
                    act = _parse_action(p, offset=1)
                    layer = {"b": "p", "lb": "l", "ab": "a"}[key]
                    cfg["buttons"][btn_idx][layer] = act
            continue

        # Gesture: g=GestureStr,Action[,Arg1[,Arg2]]
        if key == "g":
            p = val.split(",")
            if len(p) >= 2:
                seq = p[0]
                act = _parse_action(p, offset=1)
                cfg["gestures"].append({
                    "seq": seq,
                    "t": act.get("t", 0),
                    "x": act.get("x", 0),
                    "y": act.get("y", 0),
                })
            continue

        # Ignored firmware-only keys: domemode, domegest, rnd, ackgest, etc.

    cfg["sstr_user_cnt"] = len(cfg["sstr"])
    _derive_pin_lists(cfg)
    return cfg


# ---------------------------------------------------------------------------
# Config state — loaded from example_config.txt, mutated by POST /api/config
# ---------------------------------------------------------------------------

_EXAMPLE_CONFIG = os.path.join(_PROJECT_DIR, "example_config.txt")
_config = parse_example_config(_EXAMPLE_CONFIG)

_monitor = {
    "seq": 3,
    "lines": [
        {"t": "Serial monitor initialized", "c": "info"},
        {"t": f"Loaded {len(_config['sstr'])} serial commands from config", "c": "info"},
        {"t": "Dome driver ready @ RoboClaw 128", "c": "info"},
    ],
}

_info = {
    "version":   "1.3",
    "board_rev": _BOARD["board_rev"],
    "mcu":       "ESP32-S3 N16R8",
    "date":      "Jun 23 2026",
    "drive":    "roboteq-pwm",
    "dome":     "roboclaw",
    "audio":    _config.get("audiohw", "hcr"),
    "wifi_ssid":    _config.get("wifissid", "amidala"),
    "wifi_ip":      "192.168.4.1",
    "sstr_used":    len(_config["sstr"]),
    "free_heap":    290816,
    "xbee_drive":   True,
    "xbee_dome":    False,
    "bt_connected": True,
    "dome_homed":   True,
    "dome_degrees": 127,
    # Which role (issue #147) actually occupies each reassignable physical
    # port -- mirrors wifi_ap.cpp's handleApiInfo() for the default build
    # (RoboClaw dome on Serial1, Roboteq-PWM drive needs no serial port).
    "serial1_role": "roboclaw",
    "serial2_role": "unused",
}

# Mock for the Debugging page's log viewer (issue #199) -- there's no
# real SD card here, so a couple of canned "completed session" files stand in
# for whatever real debug_NNNNN.log files would look like.
_LOG_FILES = {
    "debug_00001.log": (
        "=== debug log session start ===\n"
        "i LOG: Amidala boot\n"
        "i LOG: WiFi AP up (amidala, 192.168.4.1)\n"
        "t > :LD00\n"
    ),
    "debug_00002.log": (
        "=== debug log session start ===\n"
        "i LOG: Amidala boot\n"
        "r S0: BD:FLUTTER\n"
    ),
}

_bt_state = {
    "addr":     _config.get("btaddr", ""),
    "scanning": False,
    "results":  [],
}

# Mock for /api/gesture/capture/*: there's no real stick here to draw with, so
# each status poll while active reveals one more character of a canned demo
# sequence -- enough to preview the live "Drawing: ..." UI locally. Ends only
# on an explicit stop (mirrors the real flow, which waits for L3 or Done).
_capture_state = {
    "active":   False,
    "done":     False,
    "seq":      "",
    "demo":     "258A",
    "revealed": 0,
}

# Mock for /api/xbee/{query,set,status} (issue #213) -- there's no real XBee
# to round-trip an AT command with, so this simulates a short "busy" window
# (a couple of status polls) before settling into "done", enough to preview
# the connectivity page's live PAN ID / coordinator-role panel locally.
_xbee_at_state = {
    "busy_polls_remaining": 0,
    "state":       "idle",   # idle | busy | done | failed | timeout
    "cmd":         "",
    "panid":       "4133",   # mock current PAN ID, hex, unpadded like real hardware
    "coordinator": True,     # mock current CE state
    "encrypted":   False,    # mock current EE state
    "joinwindow":  "FE",     # mock current NJ (Digi's default: open 254 s after start)
    "keyhex":      "",       # mock droid copy of KY (params.xbeekey), hex
}


# Mirrors of include/xbee_link_key.h (the Snips controller's text link key).
def _link_key_hex_from_text(text):
    text = text.rstrip(" ").upper()
    if not 1 <= len(text) <= 16 or not re.fullmatch(r"[A-Z0-9 -]+", text):
        return None
    return "".join(f"{ord(c):02X}" for c in text)


def _link_key_text_from_hex(hex_key):
    if not hex_key or len(hex_key) % 2 or len(hex_key) > 32:
        return ""
    try:
        text = bytes.fromhex(hex_key).decode("ascii")
    except ValueError:
        return ""
    if not re.fullmatch(r"[A-Z0-9 -]+", text) or text.endswith(" "):
        return ""
    return text

_CSP = ("default-src 'self'; "
        "script-src 'self' 'unsafe-inline'; "
        "style-src 'self' 'unsafe-inline'; "
        "connect-src 'self'")


class _Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=_WEB_DIR, **kwargs)

    def end_headers(self):
        self.send_header("Content-Security-Policy", _CSP)
        super().end_headers()

    # ------------------------------------------------------------------ GET --
    def do_GET(self):
        path = urlparse(self.path).path

        if path == "/api/config":
            self._json(_config)
            return
        if path == "/api/info":
            info = dict(_info)
            info["debugmode"] = _config.get("debugmode") == "y"
            self._json(info)
            return
        if path == "/api/logs":
            qs = parse_qs(urlparse(self.path).query)
            if "file" in qs:
                self._text(_LOG_FILES.get(qs["file"][0], ""),
                           status=200 if qs["file"][0] in _LOG_FILES else 404)
                return
            active = _config.get("debugmode") == "y"
            files = [{"name": n, "size": len(c)} for n, c in _LOG_FILES.items()]
            self._json({
                "active": active,
                "current": "debug_00002.log" if active else "",
                "files": files,
            })
            return
        if path == "/api/configfile":
            try:
                with open(_EXAMPLE_CONFIG, encoding="utf-8", errors="replace") as f:
                    self._text(f.read())
            except FileNotFoundError:
                self._text("", status=404)
            return
        if path == "/api/monitor":
            self._json(_monitor)
            return
        if path == "/api/bt/status":
            self._json({
                "connected": bool(_bt_state["addr"]),
                "addr": _bt_state["addr"],
                "scanning": _bt_state["scanning"],
                "local_addr": "AA:BB:CC:DD:EE:FF",
            })
            return
        if path == "/api/bt/results":
            self._json(_bt_state["results"])
            return
        if path == "/api/gesture/capture/status":
            if _capture_state["active"] and _capture_state["revealed"] < len(_capture_state["demo"]):
                _capture_state["revealed"] += 1
                _capture_state["seq"] = _capture_state["demo"][:_capture_state["revealed"]]
            self._json({
                "active": _capture_state["active"],
                "done":   _capture_state["done"],
                "seq":    _capture_state["seq"],
            })
            return
        if path == "/api/xbee/linkkey":
            self._json({"hex": _xbee_at_state["keyhex"],
                        "text": _link_key_text_from_hex(_xbee_at_state["keyhex"])})
            return
        if path == "/api/xbee/status":
            if _xbee_at_state["state"] == "busy":
                _xbee_at_state["busy_polls_remaining"] -= 1
                if _xbee_at_state["busy_polls_remaining"] <= 0:
                    _xbee_at_state["state"] = "done"
            cmd = _xbee_at_state["cmd"]
            if cmd == "ID":
                value = _xbee_at_state["panid"]
            elif cmd == "EE":
                value = "1" if _xbee_at_state["encrypted"] else "0"
            elif cmd == "NJ":
                value = _xbee_at_state["joinwindow"]
            else:
                value = "1" if _xbee_at_state["coordinator"] else "0"
            self._json({
                "state":  _xbee_at_state["state"],
                "status": 0,
                "value":  value,
            })
            return
        if path == "/api/periscope/seqs":
            self._json(_config.get("periscope_seqs", {}))
            return
        if path == "/api/wcb/status":
            enabled    = _config.get("wcbenable") == "y"
            configured = enabled and bool(_config.get("wcbpassword")) \
                         and _config.get("wcbquantity", 0) > 0 \
                         and 1 <= _config.get("wcbid", 0) <= 20
            # Mock server has no real mesh -- simulate a clean join once
            # configured, purely so the UI has something to preview locally.
            running = configured
            joined  = configured
            self._json({
                "enabled": enabled,
                "configured": configured,
                "running": running,
                "joined": joined,
                "neighbor_count": 1 if joined else 0,
                "device_id": _config.get("wcbid", 0),
                "quantity": _config.get("wcbquantity", 0),
                "reboot_required": False,
            })
            return

        # Map extension-less paths to .html (e.g. /config/general → general.html)
        local = os.path.join(_WEB_DIR, path.lstrip("/"))
        if not os.path.exists(local) and not os.path.splitext(path)[1]:
            candidate = local + ".html"
            if os.path.exists(candidate):
                self.path = path + ".html"

        super().do_GET()

    # ----------------------------------------------------------------- POST --
    def do_POST(self):
        path   = urlparse(self.path).path
        length = int(self.headers.get("Content-Length", 0))
        body   = self.rfile.read(length).decode()
        params = {k: v[0] for k, v in parse_qs(body).items()}
        key    = params.get("key", "")
        value  = params.get("value", "")

        if path == "/update":
            print(f"  OTA    {length} bytes received — simulating flash")
            _info["version"] = "1.4"
            _info["date"]    = "Jun 19 2026"
            _monitor["lines"].append({"t": "OTA: flash complete (simulated)", "c": "info"})
            _monitor["seq"] += 1
            self._text("OK")
            return
        if path == "/api/reboot":
            print("  REBOOT (simulated -- dev server stays up)")
            _monitor["lines"].append({"t": "RESTART requested via web UI", "c": "info"})
            _monitor["seq"] += 1
            self._text("OK")
            return
        if path == "/api/estop":
            print("  ESTOP!")
            _monitor["lines"].append({"t": "! EMERGENCY STOP", "c": "info"})
            for cmd in _config.get("estop_cmds", []):
                _monitor["lines"].append({"t": cmd, "c": "tx"})
            _monitor["seq"] += 1
            self._text("OK")
            return
        if path == "/api/resume":
            print("  RESUME")
            _monitor["lines"].append({"t": "RESUME", "c": "info"})
            for cmd in _config.get("resume_cmds", []):
                _monitor["lines"].append({"t": cmd, "c": "tx"})
            _monitor["seq"] += 1
            self._text("OK")
            return
        if path == "/api/monitor":
            cmd = params.get("cmd", "")
            print(f"  SERIAL  {cmd!r}")
            _monitor["lines"].append({"t": "> " + cmd, "c": "tx"})
            _monitor["lines"].append({"t": "  (echoed by dev server)", "c": "info"})
            _monitor["seq"] += 1
            if len(_monitor["lines"]) > 256:
                _monitor["lines"] = _monitor["lines"][-256:]
            self._text("OK")
            return
        if path == "/api/bt/scan":
            print("  BT      scan started")
            _bt_state["scanning"] = True
            _bt_state["results"] = [
                {"addr": "AA:BB:CC:DD:EE:01", "name": "Xbox Wireless Controller", "rssi": -62},
                {"addr": "AA:BB:CC:DD:EE:02", "name": "8BitDo Pro 2",             "rssi": -74},
                {"addr": "AA:BB:CC:DD:EE:03", "name": "",                         "rssi": -81},
            ]
            _bt_state["scanning"] = False
            self._json({"ok": True})
            return
        if path == "/api/bt/pair":
            addr = params.get("addr", "")
            print(f"  BT      pair {addr!r}")
            _bt_state["addr"] = addr
            _config["btaddr"] = addr
            _monitor["lines"].append({"t": f"BT: pairing with {addr}", "c": "info"})
            _monitor["seq"] += 1
            self._json({"ok": True})
            return
        if path == "/api/bt/forget":
            print("  BT      forget")
            _bt_state["addr"] = ""
            _config["btaddr"] = ""
            _monitor["lines"].append({"t": "BT: cleared pairing", "c": "info"})
            _monitor["seq"] += 1
            self._json({"ok": True})
            return
        if path == "/api/gesture/capture/start":
            if _capture_state["active"]:
                self._text("capture already in progress", status=409)
                return
            print("  GESTURE capture start")
            _capture_state["active"] = True
            _capture_state["done"] = False
            _capture_state["seq"] = ""
            _capture_state["revealed"] = 0
            self._json({"ok": True})
            return
        if path == "/api/gesture/capture/stop":
            print(f"  GESTURE capture stop (seq={_capture_state['seq']!r})")
            _capture_state["active"] = False
            _capture_state["done"] = True
            self._json({"ok": True})
            return
        if path == "/api/xbee/query":
            if _xbee_at_state["state"] == "busy":
                self._text("an XBee AT command is already in progress", status=409)
                return
            cmd = params.get("cmd", "")
            print(f"  XBEE    query {cmd!r}")
            _xbee_at_state["cmd"] = cmd
            _xbee_at_state["state"] = "busy"
            _xbee_at_state["busy_polls_remaining"] = 2
            self._json({"ok": True})
            return
        if path == "/api/xbee/set":
            if _xbee_at_state["state"] == "busy":
                self._text("an XBee AT command is already in progress", status=409)
                return
            cmd = params.get("cmd", "")
            value = params.get("value", "")
            if cmd == "KY":
                # Same rules as the firmware's handleApiXbeeSet(): typed text
                # (text=) or raw hex (value=). Never echo the key.
                if "value" not in params:
                    value = _link_key_hex_from_text(params.get("text", ""))
                    if value is None:
                        self._text("link key must be 1-16 characters: A-Z, 0-9, space or dash", status=400)
                        return
                elif not re.fullmatch(r"[0-9A-Fa-f]{1,32}", value) or not value.strip("0"):
                    self._text("link key must be 1-32 hex digits, not all zeros", status=400)
                    return
                _xbee_at_state["keyhex"] = value.upper()
                print("  XBEE    set 'KY'=<link key>")
            else:
                print(f"  XBEE    set {cmd!r}={value!r}")
            if cmd == "ID":
                _xbee_at_state["panid"] = value.lstrip("0") or "0"
            elif cmd == "CE":
                _xbee_at_state["coordinator"] = value == "1"
            elif cmd == "EE":
                _xbee_at_state["encrypted"] = value == "1"
            elif cmd == "NJ":
                _xbee_at_state["joinwindow"] = value.upper().lstrip("0") or "0"
            _xbee_at_state["cmd"] = cmd
            _xbee_at_state["state"] = "busy"
            _xbee_at_state["busy_polls_remaining"] = 3  # SET + WR takes a tick longer
            self._json({"ok": True})
            return
        if path == "/api/dome":
            cmd = params.get("cmd", "")
            print(f"  DOME    {cmd!r}")
            _monitor["lines"].append({"t": "dome=" + cmd, "c": "tx"})
            _monitor["seq"] += 1
            self._text("OK")
            return
        if path == "/api/gadget-cmd":
            cmd = params.get("cmd", "")
            print(f"  GADGET  {cmd!r}")
            _monitor["lines"].append({"t": "> " + cmd, "c": "tx"})
            _monitor["seq"] += 1
            self._text("OK")
            return
        if path == "/api/periscope/seqs":
            self._json(_config.get("periscope_seqs", {}))
            return
        if path == "/api/periscope/seq":
            slot = params.get("slot", "")
            name = params.get("name", "")
            seq  = params.get("seq", "")
            if not slot.isdigit() or not seq:
                self._text("slot and seq required", 400)
                return
            n = int(slot)
            if not (0 <= n <= 100):
                self._text("slot must be 0-100", 400)
                return
            cmd = f"#PS{n}:{seq}"
            print(f"  PERISCP store seq {n}: {seq!r}")
            _monitor["lines"].append({"t": "> " + cmd, "c": "tx"})
            _monitor["seq"] += 1
            _config["periscope_seqs"][str(n)] = {"name": name, "seq": seq}
            self._json({"ok": True})
            return
        if path == "/api/periscope/seq/delete":
            slot = params.get("slot", "")
            if not slot.isdigit():
                self._text("slot required", 400)
                return
            n = int(slot)
            cmd = f"#PD{n}"
            print(f"  PERISCP delete seq {n}")
            _monitor["lines"].append({"t": "> " + cmd, "c": "tx"})
            _monitor["seq"] += 1
            _config["periscope_seqs"].pop(str(n), None)
            self._json({"ok": True})
            return
        if path == "/api/serial":
            idx = int(params.get("idx", 0))
            sstr = _config.get("sstr", [])
            if 1 <= idx <= len(sstr):
                s = sstr[idx - 1]
                print(f"  SERIAL  idx={idx} name={s['n']!r} str={s['s']!r}")
                _monitor["lines"].append({"t": "> " + s["s"], "c": "tx"})
                _monitor["seq"] += 1
                self._text("OK")
            else:
                self._text("idx out of range", 400)
            return
        if path == "/api/hcr":
            cmd = params.get("cmd", "")
            if cmd == "muse":
                print("  HCR     muse toggle")
                _monitor["lines"].append({"t": "HCR: muse toggle", "c": "tx"})
            elif cmd == "emote":
                emo = int(params.get("emotion", 0))
                lvl = int(params.get("level", 0))
                print(f"  HCR     emote={emo} level={lvl}")
                _monitor["lines"].append({"t": f"HCR: emote={emo} level={lvl}", "c": "tx"})
            else:
                self._text("unknown cmd", 400)
                return
            _monitor["seq"] += 1
            self._text("OK")
            return
        if path == "/api/volume":
            vol = int(params.get("vol", 50))
            ch  = int(params.get("ch",  0))
            ch_names = {0: "global", 1: "voice", 2: "ch-A", 3: "ch-B", 4: "ch-A+B"}
            print(f"  VOLUME  {ch_names.get(ch, ch)}={vol}")
            _monitor["lines"].append({"t": f"vol: {ch_names.get(ch, ch)}={vol}", "c": "info"})
            _monitor["seq"] += 1
            self._text("OK")
            return
        if path != "/api/config":
            self._text("Not Found", 404)
            return

        # gadget_N_type — set gadget type
        if key.startswith("gadget_") and key.endswith("_type"):
            idx = int(key[7:-5])
            if 0 <= idx < len(_config["gadgets_cfg"]):
                _config["gadgets_cfg"][idx]["type"] = int(value)
                print(f"  GADGET  [{idx}] type={value}")
            self._text("OK")
            return

        # gadget_N_sstr — set gadget serial string list
        if key.startswith("gadget_") and key.endswith("_sstr"):
            idx = int(key[7:-5])
            if 0 <= idx < len(_config["gadgets_cfg"]):
                parts = [int(x) for x in value.split(",") if x.strip().isdigit() and int(x) > 0]
                _config["gadgets_cfg"][idx]["sstr"] = parts
                print(f"  GADGET  [{idx}] sstr={parts}")
            self._text("OK")
            return

        print(f"  CONFIG  {key} = {value!r}")

        # pin<N>role=<type> — pin role reassignment (issue #133)
        m = re.match(r"^pin(\d+)role$", key)
        if m:
            pin = int(m.group(1))
            if pin in _config["assignablePins"]:
                roles = _config["pinRoles"]
                i = _config["assignablePins"].index(pin)
                if value not in _config["pinAllowedRoles"][i]:
                    self._text("not supported by this header's circuit", 400)
                    return
                if value == "hall":
                    # Mirrors pin_assignment.h's applyPinRoleChange(): there's
                    # one hall input, so assigning Hall MOVES it -- whichever
                    # pin held it is demoted to Digital Out.
                    for j, r in enumerate(roles):
                        if j != i and r == "hall":
                            roles[j] = "dout"
                roles[i] = value
                _derive_pin_lists(_config)
            self._text("OK")
            return

        # domeserialport / driveserialport — mirrors serial_assignment.h's
        # applySerialPortChange(): with both subsystems using a serial link,
        # picking the other one's port SWAPS the two.
        if key in ("domeserialport", "driveserialport") and value in ("serial1", "serial2"):
            dome_active = _config.get("domehw") in ("roboclaw", "saber")
            drive_active = _config.get("drivehw") in ("sabertooth", "roboteq-serial", "roboteq-pwm-serial")
            other = "driveserialport" if key == "domeserialport" else "domeserialport"
            if dome_active and drive_active and _config[other] == value and _config[key] != value:
                _config[other] = _config[key]
            _config[key] = value
            self._text("OK")
            return

        # s=N,min,max,n,d,t,speed,reversed — servo channel config
        if key == "s":
            parts = value.split(",")
            if len(parts) >= 2:
                idx = int(parts[0]) - 1
                if 0 <= idx < len(_config["servos"]):
                    sv = _config["servos"][idx]
                    if len(parts) > 1: sv["min"] = int(parts[1])
                    if len(parts) > 2: sv["max"] = int(parts[2])
                    if len(parts) > 3: sv["n"]   = int(parts[3])
                    if len(parts) > 4: sv["d"]   = int(parts[4])
                    if len(parts) > 5: sv["t"]   = int(parts[5])
                    if len(parts) > 6: sv["sp"]  = int(parts[6])
                    if len(parts) > 7: sv["r"]   = int(parts[7])
        # sb_del_N — delete sound bank at index N
        if key.startswith("sb_del_"):
            idx = int(key[7:])
            if 0 <= idx < len(_config["sbs"]):
                _config["sbs"].pop(idx)
            self._text("OK")
            return
        # sb_N — update or append sound bank at index N; value: DIR,numfiles,[s|r]
        if key.startswith("sb_") and key[3:].isdigit():
            idx = int(key[3:])
            parts = value.split(",", 2)
            if len(parts) == 3:
                entry = {"dir": parts[0], "n": int(parts[1]), "r": parts[2] == "r"}
                if idx == len(_config["sbs"]):
                    _config["sbs"].append(entry)
                elif 0 <= idx < len(_config["sbs"]):
                    _config["sbs"][idx] = entry
            self._text("OK")
            return
        # btn_N_press / btn_N_long / btn_N_alt — update button layer action
        if key.startswith("btn_"):
            parts = key.split("_")  # ["btn", N, "press"|"long"|"alt"]
            if len(parts) == 3:
                n   = int(parts[1]) - 1
                lyr = {"press": "p", "long": "l", "alt": "a"}.get(parts[2])
                if 0 <= n < len(_config["buttons"]) and lyr:
                    if value == "altbtn":
                        _config["altbtn"] = n + 1
                        _config["buttons"][n]["p"] = {"t": 0}
                    elif value == "mutebutton":
                        _config["mutebutton"] = n + 1
                        _config["buttons"][n]["p"] = {"t": 0}
                    else:
                        nums = [int(x) for x in value.split(",") if x] if value and value != "0" else [0]
                        t = nums[0] if nums else 0
                        act = {"t": t}
                        if t == 5 and len(nums) > 1:    act["x"] = nums[1]
                        if t == 7 and len(nums) > 2:    act["x"] = nums[1]; act["y"] = nums[2]
                        if t == 9 and len(nums) > 1:    act["x"] = nums[1]
                        if t == 10 and len(nums) > 2:   act["x"] = nums[1]; act["y"] = nums[2]  # kVolumeStep
                        if t == 11 and len(nums) > 1:   act["x"] = nums[1]  # kThrottleStep
                        _config["buttons"][n][lyr] = act
            self._text("OK")
            return

        # gesture_del_N — delete gesture at index N
        if key.startswith("gesture_del_"):
            idx = int(key[12:])
            if 0 <= idx < len(_config["gestures"]):
                _config["gestures"].pop(idx)
            self._text("OK")
            return

        # gesture_add — append gesture; value: "SEQ,type[,p1[,p2]]"
        if key == "gesture_add":
            parts = value.split(",", 1)
            seq   = parts[0]
            nums  = [int(x) for x in parts[1].split(",")] if len(parts) > 1 else [0]
            t = nums[0] if nums else 0
            g = {"seq": seq, "t": t, "x": nums[1] if len(nums) > 1 else 0, "y": nums[2] if len(nums) > 2 else 0}
            _config["gestures"].append(g)
            self._text("OK")
            return

        # gesture_N — update gesture at index N; value: "SEQ,type[,p1[,p2]]"
        if key.startswith("gesture_") and key[8:].isdigit():
            idx   = int(key[8:])
            parts = value.split(",", 1)
            seq   = parts[0]
            nums  = [int(x) for x in parts[1].split(",")] if len(parts) > 1 else [0]
            t = nums[0] if nums else 0
            if 0 <= idx < len(_config["gestures"]):
                _config["gestures"][idx] = {"seq": seq, "t": t,
                                             "x": nums[1] if len(nums) > 1 else 0,
                                             "y": nums[2] if len(nums) > 2 else 0}
            self._text("OK")
            return

        # sstr_del_N — delete serial string at index N
        if key.startswith("sstr_del_"):
            idx = int(key[9:])
            if 0 <= idx < len(_config["sstr"]):
                _config["sstr"].pop(idx)
                _config["sstr_user_cnt"] = len(_config["sstr"])
        # sstr_favs — replace full favorites list; value: "1,3,5"
        elif key == "sstr_favs":
            _config["sstr_favs"] = [int(x) for x in value.split(",") if x.strip().isdigit()]
        # sstr_hidden — replace full hidden list; value: "2,4"
        elif key == "sstr_hidden":
            _config["sstr_hidden"] = [int(x) for x in value.split(",") if x.strip().isdigit()]
        # sbind_N — Snips analog binding N (0-based); empty removes it
        elif key.startswith("sbind_"):
            idx = int(key[6:])
            if 0 <= idx < 6:
                _config["snips_bindings"][idx] = _parse_binding(value) if value else _unused_binding()
        # sstr_util — replace full utility list; value: "1,4"
        elif key == "sstr_util":
            _config["sstr_util"] = [int(x) for x in value.split(",") if x.strip().isdigit()]
        # sstr_cat_del_N — delete category at index N
        elif key.startswith("sstr_cat_del_"):
            idx = int(key[13:])
            cats = _config["sstr_cats"]
            if 0 <= idx < len(cats):
                cats.pop(idx)
        # sstr_cat_add — append category; sstr_cat_N — update category at index N
        # value format: "Name|1,3,5"
        elif key == "sstr_cat_add" or (key.startswith("sstr_cat_") and key[9:].isdigit()):
            cats = _config["sstr_cats"]
            pipe = value.find("|")
            if pipe >= 0:
                cat_name = value[:pipe]
                idx_list = [int(x) for x in value[pipe+1:].split(",") if x.strip().isdigit()]
                entry = {"name": cat_name, "idx": idx_list}
                if key == "sstr_cat_add":
                    cats.append(entry)
                else:
                    idx = int(key[9:])
                    if idx == len(cats):
                        cats.append(entry)
                    elif 0 <= idx < len(cats):
                        cats[idx] = entry
        # sstr_N — update or append serial string at index N; value: "Name|str"
        elif key.startswith("sstr_") and (key[5:].isdigit() or key == "sstr_add"):
            parts = value.split("|", 1)
            name  = parts[0] if len(parts) > 0 else ""
            s     = parts[1] if len(parts) > 1 else value
            entry = {"n": name, "s": s}
            if key == "sstr_add":
                _config["sstr"].append(entry)
                _config["sstr_user_cnt"] = len(_config["sstr"])
            else:
                idx = int(key[5:])
                if idx == len(_config["sstr"]):
                    _config["sstr"].append(entry)
                    _config["sstr_user_cnt"] = len(_config["sstr"])
                elif 0 <= idx < len(_config["sstr"]):
                    _config["sstr"][idx] = entry
        # estopstr_del_N / estopstr_N / estopstr_add
        elif key.startswith("estopstr_del_"):
            idx = int(key[13:])
            if 0 <= idx < len(_config["estop_cmds"]):
                _config["estop_cmds"].pop(idx)
        elif key == "estopstr_add":
            if value and len(_config["estop_cmds"]) < 16:
                _config["estop_cmds"].append(value)
        elif key.startswith("estopstr_") and key[9:].isdigit():
            idx = int(key[9:])
            if 0 <= idx < len(_config["estop_cmds"]) and value:
                _config["estop_cmds"][idx] = value
        # resumestr_del_N / resumestr_N / resumestr_add
        elif key.startswith("resumestr_del_"):
            idx = int(key[14:])
            if 0 <= idx < len(_config["resume_cmds"]):
                _config["resume_cmds"].pop(idx)
        elif key == "resumestr_add":
            if value and len(_config["resume_cmds"]) < 16:
                _config["resume_cmds"].append(value)
        elif key.startswith("resumestr_") and key[10:].isdigit():
            idx = int(key[10:])
            if 0 <= idx < len(_config["resume_cmds"]) and value:
                _config["resume_cmds"][idx] = value
        elif key in _config:
            if key in _HEX_KEYS:
                _config[key] = value
            else:
                try:
                    _config[key] = int(value)
                except ValueError:
                    _config[key] = value
        else:
            print(f"           (unknown key — not stored)")

        self._text("OK")

    # ------------------------------------------------------------ helpers ---
    def _json(self, data: dict, status: int = 200) -> None:
        body = json.dumps(data).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Access-Control-Allow-Origin", "*")
        self.end_headers()
        self.wfile.write(body)

    def _text(self, text: str, status: int = 200) -> None:
        body = text.encode()
        self.send_response(status)
        self.send_header("Content-Type", "text/plain")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, fmt, *args):
        # Only log non-200 responses to keep the console clean
        if len(args) >= 2 and args[1] != "200":
            super().log_message(fmt, *args)


if __name__ == "__main__":
    print(f"Amidala web UI  —  dev server")
    print(f"  Serving : {_WEB_DIR}")
    print(f"  Open    : http://localhost:{_PORT}")
    print(f"  Stop    : Ctrl+C\n")
    httpd = HTTPServer(("", _PORT), _Handler)
    try:
        httpd.serve_forever()
    except KeyboardInterrupt:
        print("\nStopped.")
