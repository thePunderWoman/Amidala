// test_status_led.cpp
// Tests for include/status_led.h: the V2 STATUS LED's blink pattern.

#include "status_led.h"
#include <unity.h>
#include <initializer_list>

void setUp(void) {}
void tearDown(void) {}

void test_solid_on_while_booting() {
    for (uint32_t t : {0u, 79u, 500u, 1999u, 123456u}) TEST_ASSERT_TRUE(statusLedOn(false, t));
}

void test_heartbeat_double_blink() {
    TEST_ASSERT_TRUE(statusLedOn(true, 0));
    TEST_ASSERT_TRUE(statusLedOn(true, 79));
    TEST_ASSERT_FALSE(statusLedOn(true, 80));    // gap
    TEST_ASSERT_FALSE(statusLedOn(true, 239));
    TEST_ASSERT_TRUE(statusLedOn(true, 240));    // second blink
    TEST_ASSERT_TRUE(statusLedOn(true, 319));
    TEST_ASSERT_FALSE(statusLedOn(true, 320));   // dark for the rest of the period
    TEST_ASSERT_FALSE(statusLedOn(true, 1999));
}

void test_heartbeat_repeats_every_period() {
    for (uint32_t t = 0; t < kStatusLedPeriodMs; t += 10)
        TEST_ASSERT_EQUAL(statusLedOn(true, t), statusLedOn(true, t + 5 * kStatusLedPeriodMs));
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_solid_on_while_booting);
    RUN_TEST(test_heartbeat_double_blink);
    RUN_TEST(test_heartbeat_repeats_every_period);
    return UNITY_END();
}
