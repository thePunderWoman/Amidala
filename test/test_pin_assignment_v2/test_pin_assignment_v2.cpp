// test_pin_assignment_v2.cpp
// The V2 reassignable pin pool (include/pin_assignment.h) and its defaults
// (params.h), built with -DAMIDALA_BOARD=2 (env:native-v2).

#include "arduino_mock.h"
#include "params.h"
#include <unity.h>
#include <string.h>

void setUp(void) {}
void tearDown(void) {}

void test_pool_is_the_v2_headers_in_silkscreen_order() {
    const uint8_t expected[] = {2, 1, 7, 15, 6, 5, 4, 14};
    TEST_ASSERT_EQUAL(8, kAssignablePinCount);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, kAssignablePins, 8);
    TEST_ASSERT_EQUAL_STRING("Servo 1", pinLabelFor(2));
    TEST_ASSERT_EQUAL_STRING("Servo 4", pinLabelFor(15));
    TEST_ASSERT_EQUAL_STRING("GP 3 / PPM", pinLabelFor(4));
    TEST_ASSERT_EQUAL_STRING("Hall", pinLabelFor(14));
    TEST_ASSERT_NULL(pinLabelFor(40));   // a V1 pin
    TEST_ASSERT_EQUAL(14, kDefaultHallPin);
}

void test_servo_headers_reject_analog_and_hall() {
    // 10 k pull-down on every servo signal.
    for (uint8_t pin : {2, 1, 7, 15}) {
        TEST_ASSERT_TRUE(isRoleValidForPin(pin, PinRoleType::kServo));
        TEST_ASSERT_TRUE(isRoleValidForPin(pin, PinRoleType::kDout));
        TEST_ASSERT_TRUE(isRoleValidForPin(pin, PinRoleType::kPpm));
        TEST_ASSERT_FALSE(isRoleValidForPin(pin, PinRoleType::kAnalog));
        TEST_ASSERT_FALSE(isRoleValidForPin(pin, PinRoleType::kHall));
    }
    PinRoleValidationResult r = validateRoleForPin(2, PinRoleType::kAnalog);
    TEST_ASSERT_FALSE(r.ok);
    TEST_ASSERT_EQUAL_STRING("not supported by this header's circuit", r.reason);
}

void test_gp_headers_take_any_role() {
    for (uint8_t pin : {6, 5, 4})
        for (uint8_t r = 0; r < (uint8_t)PinRoleType::kCount; r++)
            TEST_ASSERT_TRUE(isRoleValidForPin(pin, (PinRoleType)r));
}

void test_hall_header_is_hall_or_digital_out_only() {
    // 10 k pull-up + 10 nF filter: too slow for PWM or PPM.
    TEST_ASSERT_TRUE(isRoleValidForPin(14, PinRoleType::kHall));
    TEST_ASSERT_TRUE(isRoleValidForPin(14, PinRoleType::kDout));
    TEST_ASSERT_FALSE(isRoleValidForPin(14, PinRoleType::kServo));
    TEST_ASSERT_FALSE(isRoleValidForPin(14, PinRoleType::kPpm));
    TEST_ASSERT_FALSE(isRoleValidForPin(14, PinRoleType::kAnalog));
}

void test_defaults() {
    PinRoleType roles[kAssignablePinCount];
    defaultPinRoles(roles);
    for (uint8_t i = 0; i < 4; i++) TEST_ASSERT_TRUE(PinRoleType::kServo == roles[i]);
    TEST_ASSERT_TRUE(PinRoleType::kDout == roles[4]);
    TEST_ASSERT_TRUE(PinRoleType::kDout == roles[5]);
    TEST_ASSERT_TRUE(PinRoleType::kPpm == roles[6]);
#if DOME_DRIVE == DOME_DRIVE_ROBOCLAW
    TEST_ASSERT_TRUE(PinRoleType::kHall == roles[7]);
#else
    TEST_ASSERT_TRUE(PinRoleType::kDout == roles[7]);
#endif
    // Servo channels 1-4 land on the SERVO 1-4 headers.
    TEST_ASSERT_EQUAL(2, nthPinWithRole(roles, PinRoleType::kServo, 0));
    TEST_ASSERT_EQUAL(15, nthPinWithRole(roles, PinRoleType::kServo, 3));
}

void test_sanitize_reverts_invalid_role_and_restores_hall() {
    PinRoleType roles[kAssignablePinCount];
    defaultPinRoles(roles);
    roles[0] = PinRoleType::kAnalog;   // Servo 1 can't be analog
    roles[7] = PinRoleType::kDout;     // hall moved away, nothing holds it
    sanitizePinRoles(roles, true);
    TEST_ASSERT_TRUE(PinRoleType::kServo == roles[0]);
    TEST_ASSERT_TRUE(PinRoleType::kHall == roles[pinIndexOf(14)]);
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_pool_is_the_v2_headers_in_silkscreen_order);
    RUN_TEST(test_servo_headers_reject_analog_and_hall);
    RUN_TEST(test_gp_headers_take_any_role);
    RUN_TEST(test_hall_header_is_hall_or_digital_out_only);
    RUN_TEST(test_defaults);
    RUN_TEST(test_sanitize_reverts_invalid_role_and_restores_hall);
    return UNITY_END();
}
