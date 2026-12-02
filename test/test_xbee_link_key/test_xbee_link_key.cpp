// test_xbee_link_key.cpp
// Tests for include/xbee_link_key.h -- the XBee link key (KY) typed as text,
// which must turn into the same bytes as on a Snips controller
// (SnipsControllers' test/test_link_key has the same vectors), plus the
// droid's own recorded copy of the key.

#include "xbee_link_key.h"
#include <unity.h>
#include <string.h>

void setUp(void) {}
void tearDown(void) {}

static char gHex[XBeeLinkKey::kHexLength + 1];
static char gText[XBeeLinkKey::kMaxTextLength + 1];

// The full 16 bytes the radio gets, as 32 uppercase hex digits -- what a
// Snips controller sends (ATKY with the left-padded key).
static void radioKeyHex(const char *storedHex, char out[XBeeLinkKey::kHexLength + 1]) {
    uint8_t bytes[XBeeATCommand::kLinkKeyLength];
    TEST_ASSERT_TRUE(XBeeATCommand::parseLinkKey(storedHex, bytes));
    static const char kDigits[] = "0123456789ABCDEF";
    for (size_t i = 0; i < XBeeATCommand::kLinkKeyLength; i++) {
        out[2 * i] = kDigits[bytes[i] >> 4];
        out[2 * i + 1] = kDigits[bytes[i] & 0x0F];
    }
    out[XBeeLinkKey::kHexLength] = '\0';
}

// ---- text -> hex (the handoff's first table) --------------------------------

static void assertTextKey(const char *text, const char *storedHex, const char *radioHex) {
    TEST_ASSERT_TRUE_MESSAGE(XBeeLinkKey::hexFromText(text, gHex), text);
    TEST_ASSERT_EQUAL_STRING(storedHex, gHex);
    char radio[XBeeLinkKey::kHexLength + 1];
    radioKeyHex(gHex, radio);
    TEST_ASSERT_EQUAL_STRING(radioHex, radio);
}

void test_text_vectors_match_the_snips_controller() {
    assertTextKey("R2D2", "52324432", "00000000000000000000000052324432");
    assertTextKey("A B", "412042", "00000000000000000000000000412042");
    assertTextKey("R2D2  ", "52324432", "00000000000000000000000052324432");
    assertTextKey("00", "3030", "00000000000000000000000000003030");
    assertTextKey("0", "30", "00000000000000000000000000000030");
    assertTextKey("ABCDEFGHIJKLMNOP", "4142434445464748494A4B4C4D4E4F50",
                  "4142434445464748494A4B4C4D4E4F50");
}

void test_leading_and_inner_spaces_are_kept() {
    TEST_ASSERT_TRUE(XBeeLinkKey::hexFromText(" R2", gHex));
    TEST_ASSERT_EQUAL_STRING("205232", gHex);
    TEST_ASSERT_TRUE(XBeeLinkKey::hexFromText("R  2", gHex));
    TEST_ASSERT_EQUAL_STRING("52202032", gHex);
}

void test_sixteen_characters_plus_trailing_spaces_still_fit() {
    TEST_ASSERT_TRUE(XBeeLinkKey::hexFromText("ABCDEFGHIJKLMNOP   ", gHex));
    TEST_ASSERT_EQUAL_STRING("4142434445464748494A4B4C4D4E4F50", gHex);
}

void test_bad_text_is_rejected_and_output_untouched() {
    char out[XBeeLinkKey::kHexLength + 1] = "untouched";
    TEST_ASSERT_FALSE(XBeeLinkKey::hexFromText(nullptr, out));
    TEST_ASSERT_FALSE(XBeeLinkKey::hexFromText("", out));
    TEST_ASSERT_FALSE(XBeeLinkKey::hexFromText("   ", out));
    TEST_ASSERT_FALSE(XBeeLinkKey::hexFromText("ABCDEFGHIJKLMNOPQ", out));  // 17
    TEST_ASSERT_EQUAL_STRING("untouched", out);
}

// A controller can't type these, so a key using them could never match one.
// They're refused, never changed into something else.
void test_untypeable_characters_are_rejected() {
    char out[XBeeLinkKey::kHexLength + 1] = "untouched";
    TEST_ASSERT_FALSE(XBeeLinkKey::hexFromText("R2.D2", out));
    TEST_ASSERT_FALSE(XBeeLinkKey::hexFromText("R2_D2", out));
    TEST_ASSERT_FALSE(XBeeLinkKey::hexFromText("R2\tD2", out));
    TEST_ASSERT_FALSE(XBeeLinkKey::hexFromText("\xC3\x89T\xC3\x89", out));  // UTF-8 "ÉTÉ"
    TEST_ASSERT_EQUAL_STRING("untouched", out);
}

// The dash is typeable on a Snips controller (SnipsControllers#159), so a
// key like R2-D2 must give the same bytes here: '-' is 0x2D. Unlike a
// space, a trailing dash is part of the key.
void test_dash_is_a_key_character() {
    assertTextKey("R2-D2", "52322D4432", "000000000000000000000052322D4432");
    TEST_ASSERT_TRUE(XBeeLinkKey::hexFromText("-", gHex));
    TEST_ASSERT_EQUAL_STRING("2D", gHex);
    TEST_ASSERT_TRUE(XBeeLinkKey::hexFromText("R2-", gHex));
    TEST_ASSERT_EQUAL_STRING("52322D", gHex);
    TEST_ASSERT_TRUE(XBeeLinkKey::textFromHex("52322D4432", gText));
    TEST_ASSERT_EQUAL_STRING("R2-D2", gText);
    TEST_ASSERT_TRUE(XBeeLinkKey::textFromHex("52322D", gText));
    TEST_ASSERT_EQUAL_STRING("R2-", gText);
}

// Lowercase is uppercased (the only change allowed), so "r2d2" and "R2D2"
// are the same key -- as they'd look on the controller.
void test_lowercase_is_uppercased() {
    TEST_ASSERT_TRUE(XBeeLinkKey::hexFromText("r2d2", gHex));
    TEST_ASSERT_EQUAL_STRING("52324432", gHex);
    TEST_ASSERT_TRUE(XBeeLinkKey::hexFromText("az", gHex));
    TEST_ASSERT_EQUAL_STRING("415A", gHex);
}

// '0' is 0x30, so no text key is ever the public all-zero key.
void test_text_keys_are_never_all_zero() {
    TEST_ASSERT_TRUE(XBeeLinkKey::hexFromText("0000000000000000", gHex));
    uint8_t bytes[XBeeATCommand::kLinkKeyLength];
    TEST_ASSERT_TRUE(XBeeATCommand::parseLinkKey(gHex, bytes));
}

// ---- hex -> text (the handoff's second table) -------------------------------

void test_hex_reads_back_as_the_typed_text() {
    TEST_ASSERT_TRUE(XBeeLinkKey::textFromHex("52324432", gText));
    TEST_ASSERT_EQUAL_STRING("R2D2", gText);
    TEST_ASSERT_TRUE(XBeeLinkKey::textFromHex("4a4b", gText));  // lowercase hex input
    TEST_ASSERT_EQUAL_STRING("JK", gText);
    TEST_ASSERT_TRUE(XBeeLinkKey::textFromHex("412042", gText));
    TEST_ASSERT_EQUAL_STRING("A B", gText);
    TEST_ASSERT_TRUE(XBeeLinkKey::textFromHex("4142434445464748494A4B4C4D4E4F50", gText));
    TEST_ASSERT_EQUAL_STRING("ABCDEFGHIJKLMNOP", gText);
}

void test_hex_that_is_not_typed_text_shows_as_hex() {
    char out[XBeeLinkKey::kMaxTextLength + 1] = "untouched";
    TEST_ASSERT_FALSE(XBeeLinkKey::textFromHex("C0FFEE", out));  // bytes aren't typeable
    TEST_ASSERT_FALSE(XBeeLinkKey::textFromHex("ABC", out));     // odd length
    TEST_ASSERT_FALSE(XBeeLinkKey::textFromHex("6162", out));    // "ab": lowercase
    TEST_ASSERT_FALSE(XBeeLinkKey::textFromHex("4120", out));    // trailing space
    TEST_ASSERT_FALSE(XBeeLinkKey::textFromHex("4G", out));      // not hex
    TEST_ASSERT_FALSE(XBeeLinkKey::textFromHex("", out));        // nothing recorded
    TEST_ASSERT_FALSE(XBeeLinkKey::textFromHex(nullptr, out));
    TEST_ASSERT_FALSE(XBeeLinkKey::textFromHex("414141414141414141414141414141414141", out));  // 36
    TEST_ASSERT_EQUAL_STRING("untouched", out);
}

void test_round_trip_for_every_typeable_character() {
    const char typeable[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";
    for (const char *c = typeable; *c; ++c) {
        char textIn[3] = {'X', *c, '\0'};  // 'X' first so a space isn't trailing-only
        TEST_ASSERT_TRUE(XBeeLinkKey::hexFromText(textIn, gHex));
        if (*c == ' ') {
            // "X " trims to "X"
            TEST_ASSERT_TRUE(XBeeLinkKey::textFromHex(gHex, gText));
            TEST_ASSERT_EQUAL_STRING("X", gText);
            char inner[4] = {'X', ' ', 'X', '\0'};
            TEST_ASSERT_TRUE(XBeeLinkKey::hexFromText(inner, gHex));
            TEST_ASSERT_TRUE(XBeeLinkKey::textFromHex(gHex, gText));
            TEST_ASSERT_EQUAL_STRING(inner, gText);
            continue;
        }
        TEST_ASSERT_TRUE(XBeeLinkKey::textFromHex(gHex, gText));
        TEST_ASSERT_EQUAL_STRING(textIn, gText);
    }
}

// ---- storedHex (raw hex keys, config.txt) -----------------------------------

void test_stored_hex_is_uppercase_and_unpadded() {
    TEST_ASSERT_TRUE(XBeeLinkKey::storedHex("c0ffee", gHex));
    TEST_ASSERT_EQUAL_STRING("C0FFEE", gHex);
    TEST_ASSERT_TRUE(XBeeLinkKey::storedHex("52324432", gHex));
    TEST_ASSERT_EQUAL_STRING("52324432", gHex);
    TEST_ASSERT_TRUE(XBeeLinkKey::storedHex("0123456789abcdef0123456789ABCDEF", gHex));
    TEST_ASSERT_EQUAL_STRING("0123456789ABCDEF0123456789ABCDEF", gHex);
}

// Raw hex is still accepted by the API, so the all-zero public key must
// still be refused there.
void test_stored_hex_rejects_bad_and_all_zero_keys() {
    char out[XBeeLinkKey::kHexLength + 1] = "untouched";
    TEST_ASSERT_FALSE(XBeeLinkKey::storedHex(nullptr, out));
    TEST_ASSERT_FALSE(XBeeLinkKey::storedHex("", out));
    TEST_ASSERT_FALSE(XBeeLinkKey::storedHex("0", out));
    TEST_ASSERT_FALSE(XBeeLinkKey::storedHex("00000000000000000000000000000000", out));
    TEST_ASSERT_FALSE(XBeeLinkKey::storedHex("R2D2", out));
    TEST_ASSERT_FALSE(XBeeLinkKey::storedHex("0123456789ABCDEF0123456789ABCDEF0", out));  // 33
    TEST_ASSERT_EQUAL_STRING("untouched", out);
}

// ---- PendingLinkKey -----------------------------------------------------------

void test_pending_key_is_recorded_once_the_set_completes() {
    XBeeLinkKey::PendingLinkKey pending;
    char out[XBeeLinkKey::kHexLength + 1] = "untouched";
    pending.start("52324432");
    TEST_ASSERT_TRUE(pending.pending());
    TEST_ASSERT_FALSE(pending.settle(XBeeATSession::kAwaitingValue, out));
    TEST_ASSERT_FALSE(pending.settle(XBeeATSession::kAwaitingWrite, out));
    TEST_ASSERT_EQUAL_STRING("untouched", out);
    TEST_ASSERT_TRUE(pending.settle(XBeeATSession::kDone, out));
    TEST_ASSERT_EQUAL_STRING("52324432", out);
    // Only once: a later poll of the same finished action records nothing.
    TEST_ASSERT_FALSE(pending.pending());
    TEST_ASSERT_FALSE(pending.settle(XBeeATSession::kDone, out));
}

// The radio didn't take the key, so the droid must not claim it holds it.
void test_failed_or_timed_out_set_records_nothing() {
    const XBeeATSession::State outcomes[] = {
        XBeeATSession::kFailed, XBeeATSession::kTimedOut, XBeeATSession::kIdle};
    for (auto outcome : outcomes) {
        XBeeLinkKey::PendingLinkKey pending;
        char out[XBeeLinkKey::kHexLength + 1] = "untouched";
        pending.start("52324432");
        TEST_ASSERT_FALSE(pending.settle(outcome, out));
        TEST_ASSERT_FALSE(pending.pending());
        TEST_ASSERT_FALSE(pending.settle(XBeeATSession::kDone, out));
        TEST_ASSERT_EQUAL_STRING("untouched", out);
    }
}

void test_nothing_pending_records_nothing() {
    XBeeLinkKey::PendingLinkKey pending;
    char out[XBeeLinkKey::kHexLength + 1] = "untouched";
    TEST_ASSERT_FALSE(pending.settle(XBeeATSession::kDone, out));
    TEST_ASSERT_EQUAL_STRING("untouched", out);
}

int main(int /*argc*/, char ** /*argv*/) {
    UNITY_BEGIN();
    RUN_TEST(test_text_vectors_match_the_snips_controller);
    RUN_TEST(test_leading_and_inner_spaces_are_kept);
    RUN_TEST(test_sixteen_characters_plus_trailing_spaces_still_fit);
    RUN_TEST(test_bad_text_is_rejected_and_output_untouched);
    RUN_TEST(test_untypeable_characters_are_rejected);
    RUN_TEST(test_dash_is_a_key_character);
    RUN_TEST(test_lowercase_is_uppercased);
    RUN_TEST(test_text_keys_are_never_all_zero);
    RUN_TEST(test_hex_reads_back_as_the_typed_text);
    RUN_TEST(test_hex_that_is_not_typed_text_shows_as_hex);
    RUN_TEST(test_round_trip_for_every_typeable_character);
    RUN_TEST(test_stored_hex_is_uppercase_and_unpadded);
    RUN_TEST(test_stored_hex_rejects_bad_and_all_zero_keys);
    RUN_TEST(test_pending_key_is_recorded_once_the_set_completes);
    RUN_TEST(test_failed_or_timed_out_set_records_nothing);
    RUN_TEST(test_nothing_pending_records_nothing);
    return UNITY_END();
}
