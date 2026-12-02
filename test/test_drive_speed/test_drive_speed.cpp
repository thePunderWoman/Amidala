// test_drive_speed.cpp
// Tests for include/drive_speed.h -- the current drive speed cap, kept apart
// from the configured boot value (params.driveSpeedPct).

#include "drive_speed.h"
#include <unity.h>

void setUp(void) {}
void tearDown(void) {}

void test_starts_uncapped_before_reset() {
    DriveSpeedCap cap;
    TEST_ASSERT_EQUAL_UINT8(100, cap.currentPct());
}

void test_reset_starts_from_the_boot_value() {
    DriveSpeedCap cap;
    cap.reset(40);
    TEST_ASSERT_EQUAL_UINT8(40, cap.currentPct());
}

void test_reset_clamps_the_boot_value() {
    DriveSpeedCap cap;
    cap.reset(150);
    TEST_ASSERT_EQUAL_UINT8(100, cap.currentPct());
}

void test_steps_move_the_current_value_and_clamp() {
    DriveSpeedCap cap;
    cap.reset(40);
    cap.step(10, true);
    TEST_ASSERT_EQUAL_UINT8(50, cap.currentPct());
    for (int i = 0; i < 10; i++) cap.step(10, true);
    TEST_ASSERT_EQUAL_UINT8(100, cap.currentPct());
    for (int i = 0; i < 20; i++) cap.step(10, false);
    TEST_ASSERT_EQUAL_UINT8(0, cap.currentPct());
}

// The bug this split fixes: stepping to 100% and restarting must come back at
// the boot value, not wherever the buttons left it.
void test_reset_after_steps_returns_to_the_boot_value() {
    const uint8_t bootPct = 40;
    DriveSpeedCap cap;
    cap.reset(bootPct);
    for (int i = 0; i < 6; i++) cap.step(10, true);
    TEST_ASSERT_EQUAL_UINT8(100, cap.currentPct());
    cap.reset(bootPct);  // next boot
    TEST_ASSERT_EQUAL_UINT8(40, cap.currentPct());
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_starts_uncapped_before_reset);
    RUN_TEST(test_reset_starts_from_the_boot_value);
    RUN_TEST(test_reset_clamps_the_boot_value);
    RUN_TEST(test_steps_move_the_current_value_and_clamp);
    RUN_TEST(test_reset_after_steps_returns_to_the_boot_value);
    return UNITY_END();
}
