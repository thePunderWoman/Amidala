// xbee_link_key.h
// Text form of the XBee's Zigbee link key (KY), and the droid's own copy of
// it. Header-only and Arduino-free, so it's covered natively
// (test/test_xbee_link_key).
//
// People type the key as text, up to 16 characters: each character's ASCII
// code is one byte of the key, so "R2D2" is stored and sent as hex 52324432
// (the radio left-pads it with zeros to 128 bits). The Snips controller does
// the same (LinkKey::hexFromText()/textFromHex() in the SnipsControllers
// repo), and the two radios only form an encrypted network if they hold the
// same key byte for byte -- so these rules must match it exactly:
//   - Characters: A-Z, 0-9, space and dash (all the controller can type;
//     the dash since SnipsControllers#159, for keys like R2-D2).
//     Lowercase a-z is uppercased; anything else is refused, never changed.
//   - Trailing spaces are dropped; leading and inner spaces are kept.
//   - 1-16 characters once trimmed.
// A text key can never be all zeros ('0' is 0x30), so it can't produce the
// public, well-known key that KY=0 means.
//
// KY is write-only on the module, so the droid keeps its own copy (params
// xbeekey, persisted as xbeekey= in config.txt) to show on the web UI: as
// hex, unpadded and uppercase, like the controller stores it.
#pragma once

#include <stddef.h>
#include <string.h>

#include "xbee_at_command.h"
#include "xbee_at_session.h"

namespace XBeeLinkKey {

constexpr size_t kHexLength = XBeeATCommand::kLinkKeyLength * 2;  // 32 (128 bits)
constexpr size_t kMaxTextLength = XBeeATCommand::kLinkKeyLength;  // one byte per character

// The characters a Snips controller's text entry can type.
static inline bool isKeyChar(char c) {
  return c == ' ' || c == '-' || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

static inline int hexDigitValue(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

// Typed text -> stored hex: two uppercase hex digits per character, written
// with a null terminator into out (needs kHexLength + 1 bytes). Returns
// false, leaving out untouched, for null input, a character outside A-Z,
// a-z, 0-9, space and dash, or text that's empty or over kMaxTextLength
// characters once trailing spaces are dropped.
static inline bool hexFromText(const char *text, char *out) {
  if (text == nullptr) return false;
  size_t length = strlen(text);
  while (length > 0 && text[length - 1] == ' ') --length;
  if (length == 0 || length > kMaxTextLength) return false;
  char hex[kHexLength + 1];
  static const char kDigits[] = "0123456789ABCDEF";
  for (size_t i = 0; i < length; ++i) {
    char c = text[i];
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    if (!isKeyChar(c)) return false;
    const unsigned char byte = (unsigned char)c;
    hex[2 * i] = kDigits[byte >> 4];
    hex[2 * i + 1] = kDigits[byte & 0x0F];
  }
  hex[2 * length] = '\0';
  memcpy(out, hex, 2 * length + 1);
  return true;
}

// Stored hex -> the text it was typed as, for display, written with a null
// terminator into out (needs kMaxTextLength + 1 bytes). Returns false,
// leaving out untouched, when the hex isn't text a controller could have
// typed (odd length, a byte outside A-Z, 0-9, space and dash, or a trailing
// space) -- e.g. a key entered as raw hex. Show the hex then.
static inline bool textFromHex(const char *hex, char *out) {
  if (hex == nullptr) return false;
  const size_t hexLength = strlen(hex);
  if (hexLength == 0 || hexLength % 2 != 0 || hexLength > kHexLength) return false;
  char text[kMaxTextLength + 1];
  const size_t length = hexLength / 2;
  for (size_t i = 0; i < length; ++i) {
    const int high = hexDigitValue(hex[2 * i]);
    const int low = hexDigitValue(hex[2 * i + 1]);
    if (high < 0 || low < 0) return false;
    const char c = (char)(high * 16 + low);
    if (!isKeyChar(c)) return false;
    text[i] = c;
  }
  if (text[length - 1] == ' ') return false;
  text[length] = '\0';
  memcpy(out, text, length + 1);
  return true;
}

// Raw hex key (as typed into the API, or read from config.txt) -> the form
// the droid stores: uppercase, unpadded, written with a null terminator into
// out (needs kHexLength + 1 bytes). Same acceptance rules as the radio path
// (XBeeATCommand::parseLinkKey: 1-32 hex digits, not all zero). Returns
// false, leaving out untouched, otherwise.
static inline bool storedHex(const char *hex, char *out) {
  uint8_t bytes[XBeeATCommand::kLinkKeyLength];
  if (!XBeeATCommand::parseLinkKey(hex, bytes)) return false;
  const size_t length = strlen(hex);
  for (size_t i = 0; i < length; ++i) {
    const char c = hex[i];
    out[i] = (c >= 'a' && c <= 'f') ? (char)(c - 'a' + 'A') : c;
  }
  out[length] = '\0';
  return true;
}

// The KY set currently in flight on the XBeeATSession, so the droid records
// the key only once the radio has actually accepted and saved it (KY then
// WR). One action at a time, like the session itself.
class PendingLinkKey {
public:
  // Call right after startSetAndPersist("KY", ...) succeeds, with the hex
  // that was sent (in stored form).
  void start(const char *hex) {
    strncpy(fHex, hex, kHexLength);
    fHex[kHexLength] = '\0';
    fPending = true;
  }

  // Call with the session's current state whenever it may have moved on
  // (status polls, and before starting another action). Returns true once,
  // copying the key into out (needs kHexLength + 1 bytes), when the tracked
  // set completed. A failed or timed-out set, or a session found idle,
  // just drops the pending key.
  bool settle(XBeeATSession::State state, char *out) {
    if (!fPending) return false;
    if (state == XBeeATSession::kAwaitingValue || state == XBeeATSession::kAwaitingWrite) return false;
    fPending = false;
    if (state != XBeeATSession::kDone) return false;
    memcpy(out, fHex, kHexLength + 1);
    return true;
  }

  bool pending() const { return fPending; }

private:
  bool fPending = false;
  char fHex[kHexLength + 1] = {0};
};

}  // namespace XBeeLinkKey
