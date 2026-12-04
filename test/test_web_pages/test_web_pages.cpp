// test_web_pages.cpp
// Tests for the web UI layer:
//   1. HTML content — verify pages reference /api/config, have back links,
//      and list the correct SCHEMA keys so renames or omissions are caught
//      at test time rather than at runtime in the browser.
//   2. JSON builder (web_api.h) — verify that buildFullConfigJson and
//      buildInfoJson produce well-formed output with the correct keys and
//      values for known AmidalaParameters states.

#include "arduino_mock.h"
#include "params.h"
#include "web_pages.h"
#include "web_api.h"
#include <unity.h>
#include <string.h>

void setUp(void)    {}
void tearDown(void) {}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static bool contains(const char* haystack, const char* needle) {
    return strstr(haystack, needle) != nullptr;
}

// ---------------------------------------------------------------------------
// Landing page (WEB_PAGE_HOME) — content checks
// ---------------------------------------------------------------------------

void test_home_page_has_info_api_endpoint() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "/api/info"));
}

void test_home_page_has_all_config_nav_links() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "/config/general"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "/config/audio"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "/config/dome"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "/config/controllers"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "/config/servos"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "/config/connectivity"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "/config/serial-strings"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "/config/gadgets"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "/config/rc-radio"));
}

void test_home_page_has_tools_nav_links() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "/droid-control"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "/monitor"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "/update"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "/safety"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "/debugging"));
}

void test_home_page_has_viewport_meta() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "viewport"));
}

void test_home_page_populates_build_strip_ids() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "bi-dr"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "bi-do"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "bi-au"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_HOME, "bi-wi"));
}

// ---------------------------------------------------------------------------
// Config pages — shared endpoint + back-link checks
// ---------------------------------------------------------------------------

void test_general_page_uses_config_endpoint() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "/api/config"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "href=\"/\""));
}

void test_general_page_has_viewport_meta() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "viewport"));
}

void test_wifi_page_uses_config_endpoint() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_WIFI, "/api/config"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_WIFI, "href=\"/\""));
}

void test_connectivity_page_has_all_sections() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "/api/config"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "href=\"/\""));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "'xbr'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "'xbl'"));
    // xbr/xbl also address Snips Controllers (issue #204), not just the
    // legacy XBee pocket remotes -- this is the only reachable page for that
    // config, so the labels must say so.
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "Snips Controller"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "'wifion'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "'wifissid'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "'wifichannel'"));
    // BT section uses standard section-label class (no custom bt-* styles needed)
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "Bluetooth Controller"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "'btcontrolleron'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "/api/bt/status"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "/api/bt/scan"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "/api/bt/pair"));
    // WCB Client section
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "WCB Client"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "'wcbenable'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "'wcboct2'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "'wcboct3'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "'wcbpassword'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "'wcbquantity'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "'wcbid'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "'outboundserial'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "/api/wcb/status"));
}

void test_connectivity_page_has_xbee_at_command_panel() {
    // PAN ID / coordinator role read+write over the module's own local AT
    // commands (issue #213) -- lives on the module itself, not params/EEPROM,
    // so this panel talks to its own dedicated endpoints rather than the
    // generic /api/config SCHEMA fields above it.
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "/api/xbee/query"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "/api/xbee/set"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "/api/xbee/status"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "PAN ID"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "Set as Coordinator"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "set as the coordinator"));
}

void test_connectivity_page_panid_uses_shared_edit_in_place_row() {
    // The PAN ID row must be built with the same buildRow() every other
    // setting on this page uses (display value + pencil -> input + SAVE/
    // cancel), not a hand-rolled always-editable input -- that's what made
    // it look different from every neighbouring row.
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "buildRow({key: 'xbee-panid'"));
    // ...with only its SAVE handler swapped out, since this value lives on
    // the XBee module (its own AT command), not in /api/config.
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "saveXbeePanId(this)"));
    TEST_ASSERT_FALSE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "xbee-panid-input"));
}

void test_connectivity_page_has_xbee_encryption_controls() {
    // EE is read live with the other module settings; KY (write-only on the
    // module) is set through the same shared edit-in-place row as PAN ID.
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "cmd=EE"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "buildRow({key: 'xbee-linkkey'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "saveXbeeLinkKey(this)"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "disableXbeeEncryption()"));
    // Never query KY: the module won't return the key, and showing a
    // bogus "0" would look like a real value. The droid's own copy is shown
    // instead.
    TEST_ASSERT_FALSE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "query', 'cmd=KY"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "/api/xbee/linkkey"));
}

void test_connectivity_page_link_key_is_typed_as_text() {
    // Same rules as a Snips controller (xbee_link_key.h): up to 16
    // characters from A-Z, 0-9, space and dash, lowercase uppercased as typed,
    // sent as text for the firmware to convert -- not as hex.
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY,
                              "key: 'xbee-linkkey', label: 'Link Key', type: 'text', maxlength: 16"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "/^[A-Z0-9 -]+$/"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "keyInp.value.toUpperCase()"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "replace(/ +$/, '')"));
    TEST_ASSERT_FALSE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "'cmd=KY&value='"));
}

void test_connectivity_page_sets_link_key_before_enabling_encryption() {
    // KY must land before EE=1, or the network re-forms encrypted with the
    // module's previous (on a fresh module, the public all-zero) key.
    const char* ky = strstr(WEB_PAGE_CONFIG_CONNECTIVITY, "'cmd=KY&text='");
    const char* ee = strstr(WEB_PAGE_CONFIG_CONNECTIVITY, "'cmd=EE&value=1'");
    TEST_ASSERT_NOT_NULL(ky);
    TEST_ASSERT_NOT_NULL(ee);
    TEST_ASSERT_TRUE(ky < ee);
}

void test_connectivity_page_disables_sleep_before_setting_coordinator() {
    // Digi's CE=1 (form network) requires SM=0 (sleep disabled) -- setting CE
    // first would just get rejected on a module currently configured to
    // sleep. The coordinator flow nests the CE=1 call inside the SM=0 call's
    // success callback, so SM=0 must appear earlier in the page source.
    const char* sm = strstr(WEB_PAGE_CONFIG_CONNECTIVITY, "cmd=SM&value=0");
    const char* ce = strstr(WEB_PAGE_CONFIG_CONNECTIVITY, "cmd=CE&value=1");
    TEST_ASSERT_NOT_NULL(sm);
    TEST_ASSERT_NOT_NULL(ce);
    TEST_ASSERT_TRUE(sm < ce);
}

void test_connectivity_page_keeps_coordinator_joining_open() {
    // Digi's default NJ=FE closes joining 254 s after the coordinator
    // starts. The panel reads NJ, offers Keep Open (NJ=FF), and Set as
    // Coordinator sends NJ=FF too -- after CE=1, since NJ only matters once
    // the module is the coordinator.
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "'cmd=NJ'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "keepXbeeJoinOpen()"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONFIG_CONNECTIVITY, "function xbeeJoinWindowText"));
    const char* ce = strstr(WEB_PAGE_CONFIG_CONNECTIVITY, "cmd=CE&value=1");
    TEST_ASSERT_NOT_NULL(ce);
    TEST_ASSERT_NOT_NULL(strstr(ce, "cmd=NJ&value=FF"));
}

void test_audio_page_uses_config_endpoint() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO, "/api/config"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO, "href=\"/\""));
}

void test_rc_radio_page_uses_config_endpoint() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_RC_RADIO, "/api/config"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_RC_RADIO, "href=\"/\""));
}

void test_dome_page_uses_config_endpoint() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DOME, "/api/config"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DOME, "href=\"/\""));
}

// ---------------------------------------------------------------------------
// Config pages — SCHEMA key checks
// ---------------------------------------------------------------------------

void test_general_page_schema_keys() {
    // Sound settings moved to audio page
    TEST_ASSERT_FALSE(contains(WEB_PAGE_GENERAL, "'volume'"));
    TEST_ASSERT_FALSE(contains(WEB_PAGE_GENERAL, "'startup'"));
    TEST_ASSERT_FALSE(contains(WEB_PAGE_GENERAL, "'rndon'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "'goslow'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "'mix12'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "'auto'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "'serialbaud'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "'serialdelim'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "'serialeol'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "'myi2c'"));
}

void test_general_page_eol_has_lf_cr_crlf_options() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "'serialeol'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "LF"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "CR"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "CRLF"));
    // Sentinel value 0 must be present for CRLF
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "'0'"));
}

void test_general_page_delimiter_uses_ascii_char_type() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "'serialdelim'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "ascii-char"));
}

void test_estop_present_on_config_pages() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "/api/estop"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO,   "/api/estop"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERVOS,  "/api/estop"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_MONITOR, "/api/estop"));
}

void test_wifi_page_schema_keys() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_WIFI, "'wifion'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_WIFI, "'wifissid'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_WIFI, "'wifipassword'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_WIFI, "'wifichannel'"));
}

void test_audio_page_schema_keys() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO, "'volume'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO, "'volumeChA'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO, "'volumeChB'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO, "'startupem'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO, "'ackem'"));
    // Sound playback settings moved here from general
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO, "'startup'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO, "'rndon'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO, "'mindelay'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO, "'maxdelay'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO, "'ackon'"));
}

void test_info_json_has_free_heap() {
    String json = buildInfoJson("pwm", "pwm", "hcr", "amidala", "192.168.4.1", 27, 290816);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"sstr_used\":27"));
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"free_heap\":290816"));
    TEST_ASSERT_FALSE(contains(json.c_str(), "sstr_max"));
}

void test_rc_radio_page_schema_keys() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_RC_RADIO, "'rcchn'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_RC_RADIO, "'rvrmin'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_RC_RADIO, "'fst'"));
}

void test_dome_page_schema_keys() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DOME, "'domespeed'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DOME, "'domeflip'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DOME, "'domercaddr'"));
}

void test_monitor_page_uses_monitor_api() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_MONITOR, "/api/monitor"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_MONITOR, "href=\"/\""));
}

void test_monitor_page_has_send_and_pause_ui() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_MONITOR, "sendCmd"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_MONITOR, "togglePause"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_MONITOR, "clearLog"));
}

// Regression: Clear used to reset _seq to -1, which poll() treats as "first
// load, show the server's entire current buffer" -- so the very next poll
// after Clear immediately re-populated everything that had just been wiped.
// clearLog() must leave _seq alone so only genuinely new lines reappear.
void test_monitor_page_clear_does_not_replay_history() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_MONITOR, "function clearLog() { logEl.innerHTML = ''; _entries = []; }"));
}

// Regression: Resume used to call a plain poll(), which appends every line
// that arrived on the server while paused -- a surprising "catch-up dump"
// for a control most users expect to mean "stop watching". Resume must
// silently resync to the server's current seq instead of replaying it.
void test_monitor_page_resume_does_not_replay_paused_traffic() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_MONITOR, "poll(_seq !== -1)"));
}

void test_monitor_page_has_wcb_filter_gated_on_status() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_MONITOR, "id=\"f-WCB\""));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_MONITOR, "/api/wcb/status"));
}

// Regression: the S1 filter button used to be shown unconditionally even
// though wifi_ap.cpp compiles out S1's RX tap entirely when the RoboClaw
// dome drive is active (ROBOCLAW_SERIAL), so the button sat there and never
// showed any traffic. It must start hidden like S2/WCB and only be unhidden
// once /api/info's serial1_role (issue #147 -- the port a binary protocol
// actually occupies is now a runtime fact, not implied by the compiled dome
// variant alone) confirms nothing has claimed it.
void test_monitor_page_s1_filter_gated_on_dome_variant() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_MONITOR,
        "id=\"f-S1\" onclick=\"toggleFilter('S1')\" title=\"S1 — Serial 1 header\" hidden"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_MONITOR, "d.serial1_role === 'unused'"));
}

// Amidala's own console output (boot banner, config dumps, command replies --
// see console.cpp's teeConsoleToMonitor()) is teed into the monitor labeled
// "LOG: ". It must have its own always-visible filter button (unlike
// S1/S2/WCB, it isn't gated on any runtime-optional feature -- the console
// always exists) and be recognized by portOf() so it gets its own toggle
// instead of falling through to "always show, no filter".
void test_monitor_page_has_log_filter_for_console_output() {
    // No "hidden" attribute -- unlike S1/S2/WCB, LOG isn't gated on any
    // runtime-optional feature, so the tag must close right after title.
    TEST_ASSERT_TRUE(contains(WEB_PAGE_MONITOR,
        "id=\"f-LOG\" onclick=\"toggleFilter('LOG')\" title=\"LOG — Amidala's own console output (boot, config dumps, command replies)\">LOG</button>"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_MONITOR, "S\\d|MESH|LOG"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_MONITOR, "LOG: true"));
}

// Regression coverage for the log-clears-itself bug: poll() used to rebuild
// the entire DOM from scratch every 1.5s (logEl.innerHTML = '' then
// re-render), resetting scroll position on every tick and making the log
// look like it cleared itself while scrolled up to read something. Fixed
// by accumulating a growing client-side history and only appending new
// lines each poll -- assert the page actually ships that fix, not the old
// wholesale-replace behavior. A later cap that trimmed old entries/DOM
// nodes once the client history grew large was removed on request -- nodes
// must persist for the life of the page view, so also assert there's no
// trim/slice of _entries left in appendEntries().
void test_monitor_page_appends_instead_of_rebuilding_on_poll() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_MONITOR, "appendEntries"));
    TEST_ASSERT_FALSE(contains(WEB_PAGE_MONITOR, "MAX_CLIENT_LINES"));
    TEST_ASSERT_FALSE(contains(WEB_PAGE_MONITOR, "_entries.slice"));
}

void test_servos_page_uses_config_endpoint() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERVOS, "/api/config"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERVOS, "href=\"/\""));
}

void test_servos_page_has_edit_ui() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERVOS, "editRow"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERVOS, "saveRow"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERVOS, "key=s&value="));
}

void test_serial_strings_page_uses_config_endpoint() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERIAL_STRINGS, "/api/config"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERIAL_STRINGS, "href=\"/\""));
}

void test_serial_strings_page_has_add_and_delete_ui() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERIAL_STRINGS, "addStr"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERIAL_STRINGS, "delStr"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERIAL_STRINGS, "sstr_del_"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERIAL_STRINGS, "confirm"));
}

void test_serial_strings_page_has_send_button() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERIAL_STRINGS, "sendStr"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERIAL_STRINGS, "sendCurrent"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERIAL_STRINGS, "/api/gadget-cmd"));
}

void test_serial_strings_page_has_filter_bar() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERIAL_STRINGS, "sstr-filter"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERIAL_STRINGS, "Filter commands"));
}

// ---------------------------------------------------------------------------
// buildFullConfigJson — JSON content
// ---------------------------------------------------------------------------

// AmidalaParameters::init() uses internal statics, so calling it on multiple
// instances in one process only fully initialises the first one.  For JSON
// builder tests we set fields explicitly after memset so every test is
// independent regardless of execution order.
static AmidalaParameters makeParams() {
    AmidalaParameters p;
    memset(&p, 0, sizeof(p));
    p.volume      = 50;
    p.startup     = true;
    p.rndon       = true;
    p.ackon       = false;
    p.goslow      = false;
    p.mix12       = false;
    p.autocorrect = false;
    p.mindelay    = 60;
    p.maxdelay    = 120;
    p.serialbaud  = 9600;
    p.serialdelim = ':';
    p.serialeol   = 13;
    p.myi2c       = 0;
    return p;
}

void test_full_config_json_wraps_in_braces() {
    AmidalaParameters p = makeParams();
    String json = buildFullConfigJson(p);
    const char* s = json.c_str();
    TEST_ASSERT_EQUAL('{', s[0]);
    TEST_ASSERT_EQUAL('}', s[strlen(s) - 1]);
}

void test_full_config_json_no_trailing_comma() {
    AmidalaParameters p = makeParams();
    String json = buildFullConfigJson(p);
    const char* s = json.c_str();
    TEST_ASSERT_NOT_EQUAL(',', s[strlen(s) - 2]);
}

void test_full_config_json_general_keys() {
    AmidalaParameters p = makeParams();
    String json = buildFullConfigJson(p);
    const char* s = json.c_str();
    TEST_ASSERT_TRUE(contains(s, "\"volume\""));
    TEST_ASSERT_TRUE(contains(s, "\"startup\""));
    TEST_ASSERT_TRUE(contains(s, "\"rndon\""));
    TEST_ASSERT_TRUE(contains(s, "\"mindelay\""));
    TEST_ASSERT_TRUE(contains(s, "\"maxdelay\""));
    TEST_ASSERT_TRUE(contains(s, "\"ackon\""));
    TEST_ASSERT_TRUE(contains(s, "\"goslow\""));
    TEST_ASSERT_TRUE(contains(s, "\"mix12\""));
    TEST_ASSERT_TRUE(contains(s, "\"auto\""));
    TEST_ASSERT_TRUE(contains(s, "\"serialbaud\""));
    TEST_ASSERT_TRUE(contains(s, "\"serialdelim\""));
    TEST_ASSERT_TRUE(contains(s, "\"serialeol\""));
    TEST_ASSERT_TRUE(contains(s, "\"myi2c\""));
}

void test_full_config_json_wifi_keys() {
    AmidalaParameters p = makeParams();
    strncpy(p.wifiSSID, "amidala", sizeof(p.wifiSSID));
    p.wifichannel = 11;
    String json = buildFullConfigJson(p);
    const char* s = json.c_str();
    TEST_ASSERT_TRUE(contains(s, "\"wifion\""));
    TEST_ASSERT_TRUE(contains(s, "\"wifissid\""));
    TEST_ASSERT_TRUE(contains(s, "\"wifipassword\""));
    TEST_ASSERT_TRUE(contains(s, "\"wifissid\":\"amidala\""));
    TEST_ASSERT_TRUE(contains(s, "\"wifichannel\":11"));
}

void test_full_config_json_debugmode_false_by_default() {
    AmidalaParameters p = makeParams();  // debugmode left zeroed = false
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"debugmode\":\"n\""));
}

void test_full_config_json_debugmode_true() {
    AmidalaParameters p = makeParams();
    p.debugmode = true;
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"debugmode\":\"y\""));
}

void test_full_config_json_xbee_hex_format() {
    AmidalaParameters p = makeParams();
    p.xbr = 0x0A1B2C3D;
    p.xbl = 0x00000000;
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"xbr\":\"0A1B2C3D\""));
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"xbl\":\"00000000\""));
}

void test_full_config_json_btaddr_empty_by_default() {
    AmidalaParameters p = makeParams();
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"btaddr\":\"\""));
}

void test_full_config_json_btaddr_stored_correctly() {
    AmidalaParameters p = makeParams();
    strncpy(p.btaddr, "AA:BB:CC:DD:EE:FF", sizeof(p.btaddr));
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"btaddr\":\"AA:BB:CC:DD:EE:FF\""));
}

void test_full_config_json_btcontrolleron_false_by_default() {
    AmidalaParameters p = makeParams(); // btcontrolleron left zeroed = false
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"btcontrolleron\":\"n\""));
}

void test_full_config_json_btcontrolleron_true() {
    AmidalaParameters p = makeParams();
    p.btcontrolleron = true;
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"btcontrolleron\":\"y\""));
}

void test_full_config_json_wcbenable_false_by_default() {
    AmidalaParameters p = makeParams(); // wcbenable left zeroed = false
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"wcbenable\":\"n\""));
}

void test_full_config_json_wcb_identity_stored_correctly() {
    AmidalaParameters p = makeParams();
    p.wcbenable = true;
    p.wcboct2 = 10;
    p.wcboct3 = 20;
    strncpy(p.wcbpassword, "hunter2mesh", sizeof(p.wcbpassword));
    p.wcbquantity = 8;
    p.wcbid = 3;
    p.outboundserial = 1;
    String json = buildFullConfigJson(p);
    const char* s = json.c_str();
    TEST_ASSERT_TRUE(contains(s, "\"wcbenable\":\"y\""));
    TEST_ASSERT_TRUE(contains(s, "\"wcboct2\":\"0A\""));
    TEST_ASSERT_TRUE(contains(s, "\"wcboct3\":\"14\""));
    TEST_ASSERT_TRUE(contains(s, "\"wcbpassword\":\"hunter2mesh\""));
    TEST_ASSERT_TRUE(contains(s, "\"wcbquantity\":8"));
    TEST_ASSERT_TRUE(contains(s, "\"wcbid\":3"));
    TEST_ASSERT_TRUE(contains(s, "\"outboundserial\":1"));
}

void test_full_config_json_hcrlink() {
    AmidalaParameters p = makeParams();
    TEST_ASSERT_TRUE(contains(buildFullConfigJson(p).c_str(), "\"hcrlink\":0"));
    p.hcrlink = 1;
    TEST_ASSERT_TRUE(contains(buildFullConfigJson(p).c_str(), "\"hcrlink\":1"));
}

void test_audio_page_has_hcr_serial_configuration_toggle() {
    // Only relevant to an HCR audio board -- the row must be gated on it.
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO, "'hcrlink'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO, "Serial Configuration"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO, "WCB Native"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_AUDIO, "key:'hcrlink'"));
}

void test_full_config_json_audio_keys() {
    AmidalaParameters p = makeParams();
    p.audiohw = 1; // AUDIO_HW_HCR
    String json = buildFullConfigJson(p);
    const char* s = json.c_str();
    TEST_ASSERT_TRUE(contains(s, "\"audiohw\":\"hcr\""));
    TEST_ASSERT_TRUE(contains(s, "\"volumeChA\""));
    TEST_ASSERT_TRUE(contains(s, "\"volumeChB\""));
    TEST_ASSERT_TRUE(contains(s, "\"startupem\""));
    TEST_ASSERT_TRUE(contains(s, "\"ackem\""));
}

void test_full_config_json_rc_radio_keys() {
    AmidalaParameters p = makeParams();
    String json = buildFullConfigJson(p);
    const char* s = json.c_str();
    TEST_ASSERT_TRUE(contains(s, "\"rcchn\""));
    TEST_ASSERT_TRUE(contains(s, "\"rcd\""));
    TEST_ASSERT_TRUE(contains(s, "\"fst\""));
    TEST_ASSERT_TRUE(contains(s, "\"rvrmin\""));
    TEST_ASSERT_TRUE(contains(s, "\"j1adjv\""));
}

void test_full_config_json_dome_keys() {
    AmidalaParameters p = makeParams();
    String json = buildFullConfigJson(p);
    const char* s = json.c_str();
    TEST_ASSERT_TRUE(contains(s, "\"domespeed\""));
    TEST_ASSERT_TRUE(contains(s, "\"domeflip\""));
    TEST_ASSERT_TRUE(contains(s, "\"domeimu\""));
    TEST_ASSERT_TRUE(contains(s, "\"domercaddr\""));
    TEST_ASSERT_TRUE(contains(s, "\"domestall\""));
    TEST_ASSERT_TRUE(contains(s, "\"domeerrlog\""));
}

void test_full_config_json_default_volume() {
    AmidalaParameters p = makeParams();
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"volume\":50"));
}

void test_full_config_json_bool_true_encodes_as_y() {
    AmidalaParameters p = makeParams();
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"startup\":\"y\""));
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"rndon\":\"y\""));
}

void test_full_config_json_bool_false_encodes_as_n() {
    AmidalaParameters p = makeParams();
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"ackon\":\"n\""));
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"goslow\":\"n\""));
}

void test_full_config_json_reflects_changed_volume() {
    AmidalaParameters p = makeParams();
    p.volume = 77;
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"volume\":77"));
}

void test_full_config_json_reflects_changed_serialbaud() {
    AmidalaParameters p = makeParams();
    p.serialbaud = 115200;
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"serialbaud\":115200"));
}

void test_full_config_json_servos_array() {
    AmidalaParameters p = makeParams(); // S[] is zeroed
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"servos\":["));
}

void test_full_config_json_servos_channel_fields() {
    AmidalaParameters p = makeParams();
    // makeParams() leaves pinRole[] all-zero (kDout), so getServoCount()
    // would be 0 and the servos array empty (issue #133, live-truncated) --
    // give channel 0 a servo-typed pin so it's actually emitted.
    p.pinRole[0] = PinRoleType::kServo;  // GPIO1
    p.S[0].min = 10;
    p.S[0].max = 170;
    p.S[0].n   = 90;
    p.S[0].d   = 5;
    p.S[0].t   = -3;
    p.S[0].s   = 75;
    p.S[0].r   = true;
    String json = buildFullConfigJson(p);
    const char* s = json.c_str();
    TEST_ASSERT_TRUE(contains(s, "\"min\":10"));
    TEST_ASSERT_TRUE(contains(s, "\"max\":170"));
    TEST_ASSERT_TRUE(contains(s, "\"sp\":75"));
    TEST_ASSERT_TRUE(contains(s, "\"r\":1"));
}

void test_full_config_json_assignable_pins_array() {
    // Fixed constant (pin_assignment.h's kAssignablePins) -- exact match.
    AmidalaParameters p = makeParams();
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"assignablePins\":[1,2,3,4,5,6,39,40,41,42,47]"));
}

void test_full_config_json_pin_role_fields() {
    // makeParams() leaves pinRole[] all-zero -- every pin defaults to kDout
    // (enum value 0) -- so doutPins should list the whole pool by default.
    AmidalaParameters p = makeParams();
    String json = buildFullConfigJson(p);
    const char* s = json.c_str();
    TEST_ASSERT_TRUE(contains(s, "\"pinRoles\":[\"dout\",\"dout\",\"dout\",\"dout\",\"dout\","
                              "\"dout\",\"dout\",\"dout\",\"dout\",\"dout\",\"dout\"]"));
    TEST_ASSERT_TRUE(contains(s, "\"doutPins\":[1,2,3,4,5,6,39,40,41,42,47]"));
    TEST_ASSERT_TRUE(contains(s, "\"analogPins\":[]"));
}

void test_full_config_json_pin_role_fields_reflect_reassignment() {
    AmidalaParameters p = makeParams();
    p.pinRole[0] = PinRoleType::kServo;   // GPIO1
    p.pinRole[1] = PinRoleType::kAnalog;  // GPIO2
    p.pinRole[7] = PinRoleType::kHall;    // GPIO40
    String json = buildFullConfigJson(p);
    const char* s = json.c_str();
    TEST_ASSERT_TRUE(contains(s, "\"pinRoles\":[\"servo\",\"analog\",\"dout\",\"dout\",\"dout\","
                              "\"dout\",\"dout\",\"hall\",\"dout\",\"dout\",\"dout\"]"));
    TEST_ASSERT_TRUE(contains(s, "\"doutPins\":[3,4,5,6,39,41,42,47]"));
    TEST_ASSERT_TRUE(contains(s, "\"analogPins\":[2]"));
}

void test_full_config_json_sstr_empty_array() {
    AmidalaParameters p = makeParams(); // serialcount == 0
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"sstr\":[]"));
}

void test_full_config_json_sstr_with_entries() {
    AmidalaParameters p = makeParams();
    p.serialcount = 2;
    strncpy(p.Str[0].name, "Leia Sequence", sizeof(p.Str[0].name));
    strncpy(p.Str[0].str,  ":LD00",         sizeof(p.Str[0].str));
    strncpy(p.Str[1].name, "Happy R2",      sizeof(p.Str[1].name));
    strncpy(p.Str[1].str,  ":001",          sizeof(p.Str[1].str));
    String json = buildFullConfigJson(p);
    const char* s = json.c_str();
    TEST_ASSERT_TRUE(contains(s, "\"sstr\":["));
    TEST_ASSERT_TRUE(contains(s, "\"n\":\"Leia Sequence\""));
    TEST_ASSERT_TRUE(contains(s, "\"s\":\":LD00\""));
    TEST_ASSERT_TRUE(contains(s, "\"n\":\"Happy R2\""));
}

// ---------------------------------------------------------------------------
// Gadgets config page
// ---------------------------------------------------------------------------

void test_gadgets_page_uses_config_endpoint() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GADGETS, "/api/config"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GADGETS, "href=\"/\""));
}

void test_gadgets_page_has_gadget_cmd_endpoint() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GADGETS, "/api/gadget-cmd"));
}

void test_gadgets_page_has_periscope_and_uppity_spinner() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GADGETS, "Periscope"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GADGETS, "Uppity Spinner"));
}

void test_gadgets_page_has_uppity_ops_and_cfg_commands() {
    // Operational commands
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GADGETS, ":PH"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GADGETS, ":PMG"));
    // Calibration commands
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GADGETS, "#PSC"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GADGETS, "#PRESTART"));
}

void test_gadgets_page_has_droid_control_link() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GADGETS, "/droid-control"));
}

void test_gadgets_page_has_no_sequence_store_endpoint() {
    // Sequence storage was removed — Uppity holds sequences in its own EEPROM
    TEST_ASSERT_FALSE(contains(WEB_PAGE_GADGETS, "/api/periscope/seq"));
}

void test_droid_control_periscope_uses_category_filter() {
    // Periscope gadget tab shows serial commands categorized as "Periscope"
    // via the existing isGadgetCat mechanism, not hardcoded button lists
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DROID_CONTROL, "isGadgetCat"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DROID_CONTROL, "catItems"));
}

// ---------------------------------------------------------------------------
// Safety page
// ---------------------------------------------------------------------------

void test_safety_page_uses_config_endpoint() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SAFETY, "/api/config"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SAFETY, "href=\"/\""));
}

void test_safety_page_has_schema_keys() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SAFETY, "'fst'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SAFETY, "'domestall'"));
}

// ---------------------------------------------------------------------------
// Controllers page
// ---------------------------------------------------------------------------

void test_controllers_page_uses_config_endpoint() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "/api/config"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "href=\"/\""));
}

void test_controllers_page_groups_serial_cmds_by_category() {
    // Serial commands are grouped by sstr_cats; optgroup labels are generated
    // dynamically so no hardcoded "Periscope" label exists in the static page.
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "sstr_cats"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "sstr_user_cnt"));
    // Uncategorised commands fall under "Serial Commands"
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "Serial Commands"));
}

void test_controllers_page_offers_each_motor_toggle() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "'All Motors On/Off'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "opt('14', 'Foot Motors On/Off'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "opt('15', 'Dome Motor On/Off'"));
    // Saved actions map back to the right option when the page loads.
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "if (act.t === 14) return '14';"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "if (act.t === 15) return '15';"));
}

void test_controllers_page_has_bluetooth_gamepad_labels() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "CONTROLLER_TYPE_BLUETOOTH"));
    // Dual-labeled face buttons so users aren't guessing Xbox vs. PlayStation.
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "A / Cross"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "B / Circle"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "X / Square"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "Y / Triangle"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "Left Bumper"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "Left Trigger"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "Right Bumper"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "Right Trigger"));
}

// ---------------------------------------------------------------------------
// Droid control page
// ---------------------------------------------------------------------------

void test_droid_control_page_uses_config_endpoint() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DROID_CONTROL, "/api/config"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DROID_CONTROL, "href=\"/\""));
}

void test_droid_control_page_has_three_tabs() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DROID_CONTROL, "Dome"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DROID_CONTROL, "Sequences"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DROID_CONTROL, "Gadgets"));
}

// ---------------------------------------------------------------------------
// Serial strings page — respects sstr_user_cnt
// ---------------------------------------------------------------------------

void test_serial_strings_page_respects_user_cnt() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERIAL_STRINGS, "sstr_user_cnt"));
}

// ---------------------------------------------------------------------------
// buildFullConfigJson — gadgets overloads
// ---------------------------------------------------------------------------

void test_full_config_json_gadgets_overload_valid_json() {
    AmidalaParameters p = makeParams();
    String gadgets = "[{\"type\":0,\"sstr\":[]}]";
    String json = buildFullConfigJson(p, gadgets);
    const char* s = json.c_str();
    TEST_ASSERT_EQUAL('{', s[0]);
    TEST_ASSERT_EQUAL('}', s[strlen(s) - 1]);
    TEST_ASSERT_TRUE(contains(s, "\"gadgets_cfg\":[{\"type\":0"));
}

void test_full_config_json_with_sstr_user_cnt() {
    AmidalaParameters p = makeParams();
    p.serialcount = 5;
    String gadgets = "[]";
    String json = buildFullConfigJson(p, gadgets, 3);
    const char* s = json.c_str();
    TEST_ASSERT_TRUE(contains(s, "\"sstr_user_cnt\":3"));
    TEST_ASSERT_EQUAL('}', s[strlen(s) - 1]);
}

void test_full_config_json_sstr_user_cnt_zero() {
    AmidalaParameters p = makeParams(); // serialcount = 0
    String json = buildFullConfigJson(p, "[]", 0);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"sstr_user_cnt\":0"));
}

// The boot value (drivespeedpct) and the current drive speed (drivespeedcur)
// are reported separately, so the Controllers page can't show a button-stepped
// speed as the boot setting.
void test_full_config_json_reports_boot_and_current_drive_speed() {
    AmidalaParameters p = makeParams();
    p.driveSpeedPct = 40;
    String json = buildFullConfigJson(p, "[]", 0, 90);
    const char* s = json.c_str();
    TEST_ASSERT_TRUE(contains(s, "\"drivespeedpct\":40,"));
    TEST_ASSERT_TRUE(contains(s, "\"drivespeedcur\":90"));
    TEST_ASSERT_TRUE(contains(s, "\"sstr_user_cnt\":0"));
    TEST_ASSERT_EQUAL('}', s[strlen(s) - 1]);
}

void test_controllers_page_shows_boot_and_current_drive_speed() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "Drive Speed at Boot"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "Current Drive Speed"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_CONTROLLERS, "drivespeedcur"));
}

// ---------------------------------------------------------------------------
// buildInfoJson — JSON content
// ---------------------------------------------------------------------------

void test_info_json_contains_version_key() {
    String json = buildInfoJson("roboteq-pwm", "roboclaw", "hcr", "amidala", "192.168.4.1");
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"version\""));
}

void test_info_json_contains_board_rev_and_mcu() {
    String json = buildInfoJson("roboteq-pwm", "roboclaw", "hcr", "amidala", "192.168.4.1");
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"board_rev\":\"1.2\""));
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"mcu\":\"ESP32-S3 N16R8\""));
}

void test_info_json_drive_string_appears() {
    String json = buildInfoJson("roboteq-pwm", "roboclaw", "hcr", "amidala", "192.168.4.1");
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"roboteq-pwm\""));
}

void test_info_json_null_drive_emits_null() {
    String json = buildInfoJson(nullptr, nullptr, "hcr", "amidala", "192.168.4.1");
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"drive\":null"));
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"dome\":null"));
}

void test_info_json_ssid_appears() {
    String json = buildInfoJson("pwm", "pwm", "hcr", "myrobot", "192.168.4.1");
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"wifi_ssid\":\"myrobot\""));
}

void test_info_json_wraps_in_braces() {
    String json = buildInfoJson("pwm", "pwm", "hcr", "amidala", "192.168.4.1");
    const char* s = json.c_str();
    TEST_ASSERT_EQUAL('{', s[0]);
    TEST_ASSERT_EQUAL('}', s[strlen(s) - 1]);
}

void test_info_json_has_xbee_and_bt_fields_default_false() {
    String json = buildInfoJson("pwm", "pwm", "hcr", "amidala", "192.168.4.1");
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"xbee_drive\":false"));
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"xbee_dome\":false"));
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"bt_connected\":false"));
}

void test_info_json_xbee_drive_true() {
    String json = buildInfoJson("pwm", "pwm", "hcr", "amidala", "192.168.4.1",
                                0, 0, /*xbeeDrive=*/true);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"xbee_drive\":true"));
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"xbee_dome\":false"));
}

void test_info_json_bt_connected_true() {
    String json = buildInfoJson("pwm", "pwm", "hcr", "amidala", "192.168.4.1",
                                0, 0, false, false, /*btConnected=*/true);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"bt_connected\":true"));
}

void test_info_json_dome_homed_and_degrees() {
    String json = buildInfoJson("pwm", "pwm", "hcr", "amidala", "192.168.4.1",
                                0, 0, false, false, false,
                                /*domeHomed=*/true, /*domeDegrees=*/127);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"dome_homed\":true"));
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"dome_degrees\":127"));
}

void test_info_json_dome_not_homed_default() {
    String json = buildInfoJson("pwm", "pwm", "hcr", "amidala", "192.168.4.1");
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"dome_homed\":false"));
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"dome_degrees\":0"));
}

void test_info_json_debugmode_false_by_default() {
    String json = buildInfoJson("pwm", "pwm", "hcr", "amidala", "192.168.4.1");
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"debugmode\":false"));
}

void test_info_json_debugmode_true() {
    String json = buildInfoJson("pwm", "pwm", "hcr", "amidala", "192.168.4.1",
                                0, 0, false, false, false, false, 0,
                                nullptr, nullptr, /*debugMode=*/true);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"debugmode\":true"));
}

// ---------------------------------------------------------------------------
// Debugging page (issue #199) — debug-mode log capture + config.txt viewer
// ---------------------------------------------------------------------------

void test_debugging_page_uses_config_endpoint() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DEBUGGING, "/api/config"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DEBUGGING, "href=\"/\""));
}

void test_debugging_page_has_debugmode_toggle() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DEBUGGING, "'debugmode'"));
}

void test_debugging_page_has_log_and_configfile_endpoints() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DEBUGGING, "/api/logs"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DEBUGGING, "/api/configfile"));
}

void test_diagnostics_page_has_connectivity_rows() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DIAGNOSTICS, "conn-xd"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DIAGNOSTICS, "conn-xo"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DIAGNOSTICS, "conn-bt"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DIAGNOSTICS, "dome-pos"));
}

void test_diagnostics_page_polls_api_info() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DIAGNOSTICS, "/api/info"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DIAGNOSTICS, "xbee_drive"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DIAGNOSTICS, "dome_homed"));
}

// With Snips controllers, the connectivity rows name them instead of the
// XBee remotes (xbee_drive/xbee_dome carry their state, see handleApiInfo).
void test_diagnostics_labels_snips_controllers() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DIAGNOSTICS, "Snips Right"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DIAGNOSTICS, "Snips Left"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DIAGNOSTICS, "controllertype"));
}

// ---------------------------------------------------------------------------
// Board pin labels -- the UI must never show firmware pin numbers
// ---------------------------------------------------------------------------
// End users identify pins by what's printed on the board (A1, D2, Servo 3,
// PPMIN), not by the ESP32's GPIO numbers, which mean nothing to them. This
// scans every embedded page (markup, scripts and comments alike, so a
// label, tooltip, or template string can't slip through) for the word.
// If it trips, label the pin with pinLabel() from web/assets/edit.js or
// drop the number; internal identifiers/comments should say "pin".

void test_no_embedded_page_mentions_gpio() {
    struct Page { const char *name; const char *html; };
    const Page pages[] = {
        {"HOME", WEB_PAGE_HOME}, {"GENERAL", WEB_PAGE_GENERAL},
        {"CONFIG_CONNECTIVITY", WEB_PAGE_CONFIG_CONNECTIVITY},
        {"WIFI", WEB_PAGE_WIFI}, {"AUDIO", WEB_PAGE_AUDIO},
        {"RC_RADIO", WEB_PAGE_RC_RADIO}, {"DOME", WEB_PAGE_DOME},
        {"SERIAL_STRINGS", WEB_PAGE_SERIAL_STRINGS}, {"GADGETS", WEB_PAGE_GADGETS},
        {"SERVOS", WEB_PAGE_SERVOS}, {"PINS", WEB_PAGE_PINS},
        {"SERIAL_PORTS", WEB_PAGE_SERIAL_PORTS}, {"CONTROLLERS", WEB_PAGE_CONTROLLERS},
        {"DROID_CONTROL", WEB_PAGE_DROID_CONTROL}, {"SAFETY", WEB_PAGE_SAFETY},
        {"MONITOR", WEB_PAGE_MONITOR}, {"UPDATE", WEB_PAGE_UPDATE},
        {"COMING_SOON", WEB_PAGE_COMING_SOON}, {"DIAGNOSTICS", WEB_PAGE_DIAGNOSTICS},
        {"DEBUGGING", WEB_PAGE_DEBUGGING},
    };
    for (const Page &pg : pages) {
        TEST_ASSERT_FALSE_MESSAGE(contains(pg.html, "GPIO"), pg.name);
        TEST_ASSERT_FALSE_MESSAGE(contains(pg.html, "gpio"), pg.name);
    }
}

void test_full_config_json_pin_labels_cover_every_assignable_pin() {
    // The firmware sends the silkscreen labels (pin_assignment.h), so a pin
    // can't reach the UI unlabeled. Spot-check against the V1 silkscreen.
    AmidalaParameters p = makeParams();
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(),
        "\"pinLabels\":[\"Analog A1\",\"Analog A2\",\"Servo 1\",\"Servo 2\",\"Servo 3\","
        "\"Servo 4\",\"Digital D1\",\"Digital D2\",\"Digital D3\",\"Digital D4\",\"PPMIN\"]"));
}

void test_full_config_json_pin_allowed_roles_follow_adc1() {
    // V1 headers take any role; Analog only on the ADC1 pins (GPIO1-10).
    AmidalaParameters p = makeParams();
    String json = buildFullConfigJson(p);
    const char *s = json.c_str();
    TEST_ASSERT_TRUE(contains(s, "\"pinAllowedRoles\":[[\"dout\",\"analog\",\"ppm\",\"servo\",\"hall\"]"));
    TEST_ASSERT_TRUE(contains(s, "[\"dout\",\"ppm\",\"servo\",\"hall\"]]"));  // GPIO47, last
}

void test_full_config_json_main_serial_label() {
    AmidalaParameters p = makeParams();
    String json = buildFullConfigJson(p);
    TEST_ASSERT_TRUE(contains(json.c_str(), "\"mainSerialLabel\":\"Serial 0\""));
}

void test_pin_pages_load_labels_from_config() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_PINS, "setPinLabels(d);"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DIAGNOSTICS, "setPinLabels(cfg);"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_PINS, "d.pinAllowedRoles"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERIAL_PORTS, "d.mainSerialLabel"));
}

void test_pins_page_rows_use_board_labels() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_PINS, "label: pinLabel(pin)"));
}

// Hall is a single input, so picking it on another pin moves it in one step
// (firmware demotes the old pin) instead of being rejected. The page must
// say so on the option, and reload afterward because the OTHER row changed
// server-side too.
void test_pins_page_hall_option_says_it_moves_from_the_current_pin() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_PINS, "' (moves from ' + pinLabel(holder) + ')'"));
}

void test_pins_page_reloads_after_saving_hall() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_PINS, "_configData[key] === 'hall'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_PINS, "load(); return;"));
}

// Serial ports likewise swap in one step when both subsystems use a link --
// there are only two ports, so "already in use" would make a swap impossible.
void test_serial_ports_page_offers_a_swap_instead_of_in_use() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERIAL_PORTS, "' — swaps with '"));
    TEST_ASSERT_FALSE(contains(WEB_PAGE_SERIAL_PORTS, "in use by"));
}

void test_serial_ports_page_reloads_config_after_a_save() {
    // The other row's value changes server-side on a swap.
    TEST_ASSERT_TRUE(contains(WEB_PAGE_SERIAL_PORTS, "_configData = d;\n    render();"));
}

// Regression: a setting's helper text (SCHEMA `note:`) used to be rendered
// INSIDE the row's input container (.ri, flex-shrink:0), so a long note made
// that container as wide as the text and squeezed the row label into a
// sliver (e.g. "Enable Serial 2" wrapping to three lines) while pushing the
// input off its usual position. The note is now its own full-width line
// below the row, so it can't affect the input's placement.
void test_edit_notes_render_below_the_row_not_beside_the_input() {
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "'<div class=\"edit-note\" hidden>'"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, ".row.has-note { flex-wrap: wrap;"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, ".edit-note {"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "flex: 0 0 100%"));
    // Right-aligned so it sits under the input and buttons.
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "text-align: right;\n}"));
}

void test_edit_notes_are_not_inside_the_input_container() {
    // The old markup appended the note right after the input, inside .ri.
    TEST_ASSERT_FALSE(contains(WEB_PAGE_GENERAL, "buildInput(s, val) + note"));
    TEST_ASSERT_FALSE(contains(WEB_PAGE_GENERAL, "margin-left:.3rem\">' + s.note"));
}

void test_edit_notes_toggle_with_the_edit_ui() {
    // Shown while editing, hidden again on save/cancel -- same as the input.
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "if (note) note.hidden = false;"));
    TEST_ASSERT_TRUE(contains(WEB_PAGE_GENERAL, "if (note) note.hidden = true;"));
}

void test_diagnostics_page_rows_use_board_labels() {
    // Rows are labeled by the physical header, so they stay correct when a
    // pin is reassigned (e.g. D2 traded to Hall leaves D1/D3/D4, not D1-D3).
    TEST_ASSERT_TRUE(contains(WEB_PAGE_DIAGNOSTICS, "label: pinLabel(pin)"));
}

// ---------------------------------------------------------------------------
// buttonActionJson
// ---------------------------------------------------------------------------

static ButtonAction makeAction(uint8_t type) {
    ButtonAction b;
    memset(&b, 0, sizeof(b));
    b.action = type;
    return b;
}

void test_buttonActionJson_kNone_emits_type_only() {
    ButtonAction b = makeAction(ButtonAction::kNone);
    String j = buttonActionJson(b);
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"t\":0"));
    TEST_ASSERT_FALSE(contains(j.c_str(), "\"x\""));
    TEST_ASSERT_FALSE(contains(j.c_str(), "\"y\""));
}

void test_buttonActionJson_kHCRMuse_emits_type_only() {
    ButtonAction b = makeAction(ButtonAction::kHCRMuse);
    String j = buttonActionJson(b);
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"t\":8"));
    TEST_ASSERT_FALSE(contains(j.c_str(), "\"x\""));
}

void test_buttonActionJson_kSerialStr_emits_index() {
    ButtonAction b = makeAction(ButtonAction::kSerialStr);
    b.serialid = 3;
    String j = buttonActionJson(b);
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"t\":5"));
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"x\":3"));
    TEST_ASSERT_FALSE(contains(j.c_str(), "\"y\""));
}

void test_buttonActionJson_kSerialStr_index_one() {
    ButtonAction b = makeAction(ButtonAction::kSerialStr);
    b.serialid = 1;
    String j = buttonActionJson(b);
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"x\":1"));
}

void test_buttonActionJson_kHCREmote_emits_emotion_and_level() {
    ButtonAction b = makeAction(ButtonAction::kHCREmote);
    b.emote.emotion = 2; // MAD
    b.emote.level   = 1; // STRONG
    String j = buttonActionJson(b);
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"t\":7"));
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"x\":2"));
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"y\":1"));
}

void test_buttonActionJson_kHCREmote_happy_moderate() {
    ButtonAction b = makeAction(ButtonAction::kHCREmote);
    b.emote.emotion = 0; // HAPPY
    b.emote.level   = 0; // MODERATE
    String j = buttonActionJson(b);
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"x\":0"));
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"y\":0"));
}

void test_buttonActionJson_kDomeCmd_emits_subcmd() {
    ButtonAction b = makeAction(ButtonAction::kDomeCmd);
    b.dome.subcmd = ButtonAction::kDomeRand;
    String j = buttonActionJson(b);
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"t\":9"));
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"x\":"));
    TEST_ASSERT_FALSE(contains(j.c_str(), "\"y\""));
}

void test_buttonActionJson_kDomeCmd_front_subcmd() {
    ButtonAction b = makeAction(ButtonAction::kDomeCmd);
    b.dome.subcmd = ButtonAction::kDomeFront; // kDomeFront = 2
    String j = buttonActionJson(b);
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"t\":9"));
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"x\":2"));
}

void test_buttonActionJson_kVolumeStep_emits_dir_and_target() {
    ButtonAction b = makeAction(ButtonAction::kVolumeStep);
    b.volstep.dir = 1;
    b.volstep.target = 1;
    String j = buttonActionJson(b);
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"t\":10"));
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"x\":1"));
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"y\":1"));
}

void test_buttonActionJson_kThrottleStep_emits_dir_only() {
    ButtonAction b = makeAction(ButtonAction::kThrottleStep);
    b.throttlestep.dir = 0;
    String j = buttonActionJson(b);
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"t\":11"));
    TEST_ASSERT_TRUE(contains(j.c_str(), "\"x\":0"));
    TEST_ASSERT_FALSE(contains(j.c_str(), "\"y\""));
}

void test_buttonActionJson_motor_toggles_emit_type_only() {
    uint8_t types[] = {ButtonAction::kMotorsToggle, ButtonAction::kDriveMotorsToggle,
                       ButtonAction::kDomeMotorToggle};
    const char* expected[] = {"{\"t\":13}", "{\"t\":14}", "{\"t\":15}"};
    for (int i = 0; i < 3; i++) {
        String j = buttonActionJson(makeAction(types[i]));
        TEST_ASSERT_EQUAL_STRING(expected[i], j.c_str());
    }
}

void test_buttonActionJson_wraps_in_braces() {
    ButtonAction b = makeAction(ButtonAction::kNone);
    String j = buttonActionJson(b);
    const char* s = j.c_str();
    TEST_ASSERT_EQUAL('{', s[0]);
    TEST_ASSERT_EQUAL('}', s[strlen(s) - 1]);
}

// ---------------------------------------------------------------------------
// Runner
// ---------------------------------------------------------------------------

int main(int /*argc*/, char** /*argv*/) {
    UNITY_BEGIN();

    // Landing page
    RUN_TEST(test_home_page_has_info_api_endpoint);
    RUN_TEST(test_home_page_has_all_config_nav_links);
    RUN_TEST(test_home_page_has_tools_nav_links);
    RUN_TEST(test_home_page_has_viewport_meta);
    RUN_TEST(test_home_page_populates_build_strip_ids);

    // Config pages — endpoint + back-link
    RUN_TEST(test_general_page_uses_config_endpoint);
    RUN_TEST(test_general_page_has_viewport_meta);
    RUN_TEST(test_wifi_page_uses_config_endpoint);
    RUN_TEST(test_connectivity_page_has_all_sections);
    RUN_TEST(test_connectivity_page_has_xbee_at_command_panel);
    RUN_TEST(test_connectivity_page_has_xbee_encryption_controls);
    RUN_TEST(test_connectivity_page_sets_link_key_before_enabling_encryption);
    RUN_TEST(test_connectivity_page_link_key_is_typed_as_text);
    RUN_TEST(test_connectivity_page_panid_uses_shared_edit_in_place_row);
    RUN_TEST(test_connectivity_page_disables_sleep_before_setting_coordinator);
    RUN_TEST(test_connectivity_page_keeps_coordinator_joining_open);
    RUN_TEST(test_audio_page_uses_config_endpoint);
    RUN_TEST(test_rc_radio_page_uses_config_endpoint);
    RUN_TEST(test_dome_page_uses_config_endpoint);

    // Config pages — SCHEMA keys
    RUN_TEST(test_general_page_schema_keys);
    RUN_TEST(test_general_page_eol_has_lf_cr_crlf_options);
    RUN_TEST(test_general_page_delimiter_uses_ascii_char_type);
    RUN_TEST(test_estop_present_on_config_pages);
    RUN_TEST(test_wifi_page_schema_keys);
    RUN_TEST(test_audio_page_schema_keys);
    RUN_TEST(test_rc_radio_page_schema_keys);
    RUN_TEST(test_dome_page_schema_keys);
    RUN_TEST(test_monitor_page_uses_monitor_api);
    RUN_TEST(test_monitor_page_has_send_and_pause_ui);
    RUN_TEST(test_monitor_page_clear_does_not_replay_history);
    RUN_TEST(test_monitor_page_resume_does_not_replay_paused_traffic);
    RUN_TEST(test_monitor_page_has_wcb_filter_gated_on_status);
    RUN_TEST(test_monitor_page_s1_filter_gated_on_dome_variant);
    RUN_TEST(test_monitor_page_has_log_filter_for_console_output);
    RUN_TEST(test_monitor_page_appends_instead_of_rebuilding_on_poll);
    RUN_TEST(test_servos_page_uses_config_endpoint);
    RUN_TEST(test_servos_page_has_edit_ui);
    RUN_TEST(test_serial_strings_page_uses_config_endpoint);
    RUN_TEST(test_serial_strings_page_has_add_and_delete_ui);
    RUN_TEST(test_serial_strings_page_has_send_button);
    RUN_TEST(test_serial_strings_page_has_filter_bar);
    RUN_TEST(test_serial_strings_page_respects_user_cnt);

    // Gadgets config page
    RUN_TEST(test_gadgets_page_uses_config_endpoint);
    RUN_TEST(test_gadgets_page_has_gadget_cmd_endpoint);
    RUN_TEST(test_gadgets_page_has_periscope_and_uppity_spinner);
    RUN_TEST(test_gadgets_page_has_uppity_ops_and_cfg_commands);
    RUN_TEST(test_gadgets_page_has_droid_control_link);
    RUN_TEST(test_gadgets_page_has_no_sequence_store_endpoint);

    // Safety page
    RUN_TEST(test_safety_page_uses_config_endpoint);
    RUN_TEST(test_safety_page_has_schema_keys);

    // Controllers page
    RUN_TEST(test_controllers_page_uses_config_endpoint);
    RUN_TEST(test_controllers_page_groups_serial_cmds_by_category);
    RUN_TEST(test_controllers_page_offers_each_motor_toggle);
    RUN_TEST(test_controllers_page_has_bluetooth_gamepad_labels);

    // Droid control page
    RUN_TEST(test_droid_control_page_uses_config_endpoint);
    RUN_TEST(test_droid_control_page_has_three_tabs);
    RUN_TEST(test_droid_control_periscope_uses_category_filter);

    // buildFullConfigJson
    RUN_TEST(test_full_config_json_wraps_in_braces);
    RUN_TEST(test_full_config_json_no_trailing_comma);
    RUN_TEST(test_full_config_json_general_keys);
    RUN_TEST(test_full_config_json_wifi_keys);
    RUN_TEST(test_full_config_json_debugmode_false_by_default);
    RUN_TEST(test_full_config_json_debugmode_true);
    RUN_TEST(test_full_config_json_xbee_hex_format);
    RUN_TEST(test_full_config_json_btaddr_empty_by_default);
    RUN_TEST(test_full_config_json_btaddr_stored_correctly);
    RUN_TEST(test_full_config_json_btcontrolleron_false_by_default);
    RUN_TEST(test_full_config_json_btcontrolleron_true);
    RUN_TEST(test_full_config_json_wcbenable_false_by_default);
    RUN_TEST(test_full_config_json_wcb_identity_stored_correctly);
    RUN_TEST(test_full_config_json_hcrlink);
    RUN_TEST(test_audio_page_has_hcr_serial_configuration_toggle);
    RUN_TEST(test_full_config_json_audio_keys);
    RUN_TEST(test_full_config_json_rc_radio_keys);
    RUN_TEST(test_full_config_json_dome_keys);
    RUN_TEST(test_full_config_json_default_volume);
    RUN_TEST(test_full_config_json_bool_true_encodes_as_y);
    RUN_TEST(test_full_config_json_bool_false_encodes_as_n);
    RUN_TEST(test_full_config_json_reflects_changed_volume);
    RUN_TEST(test_full_config_json_reflects_changed_serialbaud);
    RUN_TEST(test_full_config_json_servos_array);
    RUN_TEST(test_full_config_json_servos_channel_fields);
    RUN_TEST(test_full_config_json_assignable_pins_array);
    RUN_TEST(test_full_config_json_pin_role_fields);
    RUN_TEST(test_full_config_json_pin_role_fields_reflect_reassignment);
    RUN_TEST(test_full_config_json_sstr_empty_array);
    RUN_TEST(test_full_config_json_sstr_with_entries);
    RUN_TEST(test_full_config_json_gadgets_overload_valid_json);
    RUN_TEST(test_full_config_json_with_sstr_user_cnt);
    RUN_TEST(test_full_config_json_sstr_user_cnt_zero);
    RUN_TEST(test_full_config_json_reports_boot_and_current_drive_speed);
    RUN_TEST(test_controllers_page_shows_boot_and_current_drive_speed);

    // buildInfoJson
    RUN_TEST(test_info_json_contains_version_key);
    RUN_TEST(test_info_json_contains_board_rev_and_mcu);
    RUN_TEST(test_info_json_drive_string_appears);
    RUN_TEST(test_info_json_null_drive_emits_null);
    RUN_TEST(test_info_json_ssid_appears);
    RUN_TEST(test_info_json_wraps_in_braces);
    RUN_TEST(test_info_json_has_free_heap);
    RUN_TEST(test_info_json_has_xbee_and_bt_fields_default_false);
    RUN_TEST(test_info_json_xbee_drive_true);
    RUN_TEST(test_diagnostics_labels_snips_controllers);
    RUN_TEST(test_info_json_bt_connected_true);
    RUN_TEST(test_info_json_dome_homed_and_degrees);
    RUN_TEST(test_info_json_dome_not_homed_default);
    RUN_TEST(test_info_json_debugmode_false_by_default);
    RUN_TEST(test_info_json_debugmode_true);
    RUN_TEST(test_diagnostics_page_has_connectivity_rows);
    RUN_TEST(test_diagnostics_page_polls_api_info);

    // Debugging page
    RUN_TEST(test_debugging_page_uses_config_endpoint);
    RUN_TEST(test_debugging_page_has_debugmode_toggle);
    RUN_TEST(test_debugging_page_has_log_and_configfile_endpoints);

    // buttonActionJson
    RUN_TEST(test_buttonActionJson_kNone_emits_type_only);
    RUN_TEST(test_buttonActionJson_kHCRMuse_emits_type_only);
    RUN_TEST(test_buttonActionJson_kSerialStr_emits_index);
    RUN_TEST(test_buttonActionJson_kSerialStr_index_one);
    RUN_TEST(test_buttonActionJson_kHCREmote_emits_emotion_and_level);
    RUN_TEST(test_buttonActionJson_kHCREmote_happy_moderate);
    RUN_TEST(test_buttonActionJson_kDomeCmd_emits_subcmd);
    RUN_TEST(test_buttonActionJson_kDomeCmd_front_subcmd);
    RUN_TEST(test_buttonActionJson_kVolumeStep_emits_dir_and_target);
    RUN_TEST(test_buttonActionJson_kThrottleStep_emits_dir_only);
    RUN_TEST(test_buttonActionJson_wraps_in_braces);
    RUN_TEST(test_buttonActionJson_motor_toggles_emit_type_only);

    // Board pin labels
    RUN_TEST(test_no_embedded_page_mentions_gpio);
    RUN_TEST(test_full_config_json_pin_labels_cover_every_assignable_pin);
    RUN_TEST(test_full_config_json_pin_allowed_roles_follow_adc1);
    RUN_TEST(test_full_config_json_main_serial_label);
    RUN_TEST(test_pin_pages_load_labels_from_config);
    RUN_TEST(test_pins_page_rows_use_board_labels);
    RUN_TEST(test_pins_page_hall_option_says_it_moves_from_the_current_pin);
    RUN_TEST(test_pins_page_reloads_after_saving_hall);
    RUN_TEST(test_serial_ports_page_offers_a_swap_instead_of_in_use);
    RUN_TEST(test_serial_ports_page_reloads_config_after_a_save);
    RUN_TEST(test_edit_notes_render_below_the_row_not_beside_the_input);
    RUN_TEST(test_edit_notes_are_not_inside_the_input_container);
    RUN_TEST(test_edit_notes_toggle_with_the_edit_ui);
    RUN_TEST(test_diagnostics_page_rows_use_board_labels);

    return UNITY_END();
}
