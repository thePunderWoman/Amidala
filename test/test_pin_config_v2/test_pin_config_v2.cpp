// test_pin_config_v2.cpp
// Value tests for include/pin_config.h built for the V2 board
// (-DAMIDALA_BOARD=2, env:native-v2). Values are from
// PCB/v2.x/stackup/board.kdl; a failure means a pin moved.

#include "arduino_mock.h"
#include "pin_config.h"
#include "version.h"
#include <unity.h>
#include <string.h>

void setUp(void) {}
void tearDown(void) {}

void test_built_for_v2() {
    TEST_ASSERT_EQUAL(AMIDALA_BOARD_V2, AMIDALA_BOARD);
    TEST_ASSERT_EQUAL_STRING("2.0", BOARD_REV);
    TEST_ASSERT_EQUAL_STRING("Serial 3", MAIN_SERIAL_LABEL);
}

void test_servo_hall_and_gp_pins() {
    TEST_ASSERT_EQUAL(2, SERVO1_PIN);
    TEST_ASSERT_EQUAL(1, SERVO2_PIN);
    TEST_ASSERT_EQUAL(7, SERVO3_PIN);
    TEST_ASSERT_EQUAL(15, SERVO4_PIN);
    TEST_ASSERT_EQUAL(14, DOME_HALL_PIN);
    TEST_ASSERT_EQUAL(6, GP1_PIN);
    TEST_ASSERT_EQUAL(5, GP2_PIN);
    TEST_ASSERT_EQUAL(4, GP3_PIN);
    TEST_ASSERT_EQUAL(4, PPMIN_PIN);
}

void test_serial_pins() {
    TEST_ASSERT_EQUAL(39, SERIAL1_TX_PIN);   // SERIAL 1
    TEST_ASSERT_EQUAL(40, SERIAL1_RX_PIN);
    TEST_ASSERT_EQUAL(41, AUX_SERIAL_TX_PIN);  // SERIAL 2
    TEST_ASSERT_EQUAL(42, AUX_SERIAL_RX_PIN);
    TEST_ASSERT_EQUAL(43, SERIAL0_TX_PIN);   // SERIAL 3
    TEST_ASSERT_EQUAL(44, SERIAL0_RX_PIN);
}

void test_spi_sd_xbee_i2c_pins() {
    TEST_ASSERT_EQUAL(11, SPI_MOSI_PIN);
    TEST_ASSERT_EQUAL(12, SPI_SCK_PIN);
    TEST_ASSERT_EQUAL(13, SPI_MISO_PIN);
    TEST_ASSERT_EQUAL(10, SD_CS_PIN);
    TEST_ASSERT_EQUAL(21, XBEE_CS_PIN);
    TEST_ASSERT_EQUAL(47, XBEE_ATTN_PIN);
    TEST_ASSERT_EQUAL(3, SPI_SPARE_CS_PIN);
#ifdef XBEE_SLEEP_PIN
    TEST_FAIL_MESSAGE("V2 has no XBee SLEEP line");
#endif
    TEST_ASSERT_EQUAL(8, I2C_SDA_PIN);
    TEST_ASSERT_EQUAL(9, I2C_SCL_PIN);
}

void test_status_led_and_reserved_pins() {
    TEST_ASSERT_EQUAL(46, STATUS_LED_PIN);
    TEST_ASSERT_EQUAL(48, CAN_TX_PIN);
    TEST_ASSERT_EQUAL(38, CAN_RX_PIN);
    TEST_ASSERT_EQUAL(16, I2S_BCLK_PIN);
    TEST_ASSERT_EQUAL(17, I2S_LRCK_PIN);
    TEST_ASSERT_EQUAL(18, I2S_DOUT_PIN);
    TEST_ASSERT_EQUAL(45, AUDIO_MUTE_N_PIN);
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_built_for_v2);
    RUN_TEST(test_servo_hall_and_gp_pins);
    RUN_TEST(test_serial_pins);
    RUN_TEST(test_spi_sd_xbee_i2c_pins);
    RUN_TEST(test_status_led_and_reserved_pins);
    return UNITY_END();
}
