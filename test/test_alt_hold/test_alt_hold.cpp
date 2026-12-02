// test_alt_hold.cpp
// Tests for include/alt_hold.h: alt is held while any controller holds it,
// and one controller can't clear another's hold.

#include <unity.h>
#include "alt_hold.h"

void setUp(void) {}
void tearDown(void) {}

void test_starts_released() {
    AltHold alt;
    TEST_ASSERT_FALSE(alt.held());
}

void test_one_controller_holds_and_releases() {
    AltHold alt;
    alt.set(AltSource::Snips, true);
    TEST_ASSERT_TRUE(alt.held());
    alt.set(AltSource::Snips, false);
    TEST_ASSERT_FALSE(alt.held());
}

// The Snips bumper bug: the dome remote object reported "released" every
// tick while Snips held alt. That must not cancel Snips' hold.
void test_another_controller_reporting_released_does_not_clear_a_hold() {
    AltHold alt;
    alt.set(AltSource::Snips, true);
    alt.set(AltSource::XBeeDome, false);
    alt.set(AltSource::XBeeDrive, false);
    alt.set(AltSource::BTGamepad, false);
    TEST_ASSERT_TRUE(alt.held());
}

// XBee remote and BT gamepad both connected with altbtn=1: each reports its
// own button, so the gamepad's hold survives the remote's next packet.
void test_xbee_remote_packets_do_not_cancel_bt_hold() {
    AltHold alt;
    alt.set(AltSource::BTGamepad, true);
    alt.set(AltSource::XBeeDrive, false);
    TEST_ASSERT_TRUE(alt.held());
    alt.set(AltSource::BTGamepad, false);
    TEST_ASSERT_FALSE(alt.held());
}

void test_held_until_every_holder_releases() {
    AltHold alt;
    alt.set(AltSource::XBeeDrive, true);
    alt.set(AltSource::BTGamepad, true);
    alt.set(AltSource::XBeeDrive, false);
    TEST_ASSERT_TRUE(alt.held());
    alt.set(AltSource::BTGamepad, false);
    TEST_ASSERT_FALSE(alt.held());
}

void test_held_by_reports_each_source() {
    AltHold alt;
    alt.set(AltSource::XBeeDome, true);
    TEST_ASSERT_TRUE(alt.heldBy(AltSource::XBeeDome));
    TEST_ASSERT_FALSE(alt.heldBy(AltSource::XBeeDrive));
    TEST_ASSERT_FALSE(alt.heldBy(AltSource::Snips));
    TEST_ASSERT_FALSE(alt.heldBy(AltSource::BTGamepad));
}

void test_repeated_reports_are_idempotent() {
    AltHold alt;
    alt.set(AltSource::Snips, true);
    alt.set(AltSource::Snips, true);
    alt.set(AltSource::Snips, false);
    TEST_ASSERT_FALSE(alt.held());
    alt.set(AltSource::Snips, false);
    TEST_ASSERT_FALSE(alt.held());
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_starts_released);
    RUN_TEST(test_one_controller_holds_and_releases);
    RUN_TEST(test_another_controller_reporting_released_does_not_clear_a_hold);
    RUN_TEST(test_xbee_remote_packets_do_not_cancel_bt_hold);
    RUN_TEST(test_held_until_every_holder_releases);
    RUN_TEST(test_held_by_reports_each_source);
    RUN_TEST(test_repeated_reports_are_idempotent);
    return UNITY_END();
}
