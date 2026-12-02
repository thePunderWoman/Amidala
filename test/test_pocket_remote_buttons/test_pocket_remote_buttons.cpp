// test_pocket_remote_buttons.cpp
// Tests for include/pocket_remote_buttons.h -- whether the XBee drive/dome
// remote objects' buttons decide the alt/mute button state.

#include "pocket_remote_buttons.h"
#include <unity.h>

void setUp(void) {}
void tearDown(void) {}

void test_xbee_drive_remote_owns_buttons_1_to_5() {
    for (int n = 1; n <= 5; n++) TEST_ASSERT_TRUE(pocketRemoteOwnsButton(false, n, 1, 5));
    TEST_ASSERT_FALSE(pocketRemoteOwnsButton(false, 0, 1, 5));
    TEST_ASSERT_FALSE(pocketRemoteOwnsButton(false, 6, 1, 5));
}

void test_xbee_dome_remote_owns_buttons_6_to_9() {
    for (int n = 6; n <= 9; n++) TEST_ASSERT_TRUE(pocketRemoteOwnsButton(false, n, 6, 9));
    TEST_ASSERT_FALSE(pocketRemoteOwnsButton(false, 5, 6, 9));
    TEST_ASSERT_FALSE(pocketRemoteOwnsButton(false, 10, 6, 9));
}

// The bug: with Snips, alt on the right bumper is button 7, which the dome
// remote's handler used to claim and reset to "released" every tick.
void test_snips_right_bumper_alt_is_not_claimed_by_the_dome_remote() {
    const int rightBumper = 7;  // SnipsRemote::buttonNumberFor(kRight, kBumper)
    TEST_ASSERT_FALSE(pocketRemoteOwnsButton(true, rightBumper, 6, 9));
}

void test_snips_buttons_are_never_claimed_by_either_remote() {
    for (int n = 1; n <= 24; n++) {
        TEST_ASSERT_FALSE(pocketRemoteOwnsButton(true, n, 1, 5));
        TEST_ASSERT_FALSE(pocketRemoteOwnsButton(true, n, 6, 9));
    }
}

void test_bt_gamepad_owns_its_buttons_unless_snips_is_active() {
    TEST_ASSERT_TRUE(btGamepadOwnsButtons(false));   // XBee, Bluetooth, RC
    TEST_ASSERT_FALSE(btGamepadOwnsButtons(true));   // Snips
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_xbee_drive_remote_owns_buttons_1_to_5);
    RUN_TEST(test_xbee_dome_remote_owns_buttons_6_to_9);
    RUN_TEST(test_snips_right_bumper_alt_is_not_claimed_by_the_dome_remote);
    RUN_TEST(test_snips_buttons_are_never_claimed_by_either_remote);
    RUN_TEST(test_bt_gamepad_owns_its_buttons_unless_snips_is_active);
    return UNITY_END();
}
