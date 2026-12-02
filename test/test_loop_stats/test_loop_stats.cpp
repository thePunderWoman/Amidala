// test_loop_stats.cpp
// Tests for include/loop_stats.h -- main-loop pass timing and Snips
// uplink/downlink counts behind GET /api/perf.

#include "loop_stats.h"
#include <unity.h>
#include <string.h>

void setUp(void) {}
void tearDown(void) {}

void test_nothing_reported_before_the_first_window_closes() {
    LoopStats s;
    s.endPass(0, 5000, 0);
    s.endPass(5000, 9000, 500);
    TEST_ASSERT_FALSE(s.haveLast());
    TEST_ASSERT_EQUAL_UINT32(0, s.last().passes);
}

void test_window_reports_passes_max_and_average() {
    LoopStats s;
    s.endPass(0, 2000, 0);         // 2 ms, opens the window
    s.endPass(2000, 12000, 400);   // 10 ms
    s.endPass(12000, 15000, 999);  // 3 ms
    TEST_ASSERT_FALSE(s.haveLast());
    s.endPass(15000, 16000, 1000);  // 1 ms, closes the window
    TEST_ASSERT_TRUE(s.haveLast());
    TEST_ASSERT_EQUAL_UINT32(4, s.last().passes);
    TEST_ASSERT_EQUAL_UINT32(10000, s.last().maxPassUs);
    TEST_ASSERT_EQUAL_UINT32(4000, s.last().avgPassUs());  // 16 ms / 4
}

void test_uplinks_downlinks_and_frames_count_per_window() {
    LoopStats s;
    s.endPass(0, 100, 0);
    s.uplink(0);
    s.uplink(0);
    s.uplink(1);
    s.downlink(1);
    s.framesRead(3);
    s.framesRead(7);
    s.framesRead(2);
    s.uplink(5);  // not a side: ignored
    s.endPass(100, 200, 1000);
    TEST_ASSERT_EQUAL_UINT32(2, s.last().uplinks[0]);
    TEST_ASSERT_EQUAL_UINT32(1, s.last().uplinks[1]);
    TEST_ASSERT_EQUAL_UINT32(0, s.last().downlinks[0]);
    TEST_ASSERT_EQUAL_UINT32(1, s.last().downlinks[1]);
    TEST_ASSERT_EQUAL_UINT32(7, s.last().maxFramesPerPass);
}

void test_next_window_starts_from_zero() {
    LoopStats s;
    s.endPass(0, 100, 0);
    s.uplink(0);
    s.endPass(100, 50100, 1000);  // a 50 ms pass, closes window 1
    s.endPass(50100, 50200, 1500);
    s.endPass(50200, 50300, 2000);  // closes window 2
    TEST_ASSERT_EQUAL_UINT32(2, s.last().passes);
    TEST_ASSERT_EQUAL_UINT32(100, s.last().maxPassUs);
    TEST_ASSERT_EQUAL_UINT32(0, s.last().uplinks[0]);
}

void test_pass_time_survives_micros_wraparound() {
    LoopStats s;
    s.endPass(0xFFFFFF00u, 0x00000100u, 0);  // 512 us across the wrap
    s.endPass(0x100, 0x200, 1000);
    TEST_ASSERT_EQUAL_UINT32(512, s.last().maxPassUs);
}

void test_average_of_an_empty_window_is_zero() {
    LoopStats::Window w;
    TEST_ASSERT_EQUAL_UINT32(0, w.avgPassUs());
}

void test_json_has_every_field() {
    LoopStats::Window w;
    w.passes = 40;
    w.totalPassUs = 40 * 2500;
    w.maxPassUs = 9000;
    w.maxFramesPerPass = 4;
    w.uplinks[0] = 20;
    w.uplinks[1] = 33;
    w.downlinks[0] = 6;
    w.downlinks[1] = 7;
    char buf[256];
    int n = w.formatJson(buf, sizeof(buf));
    TEST_ASSERT_TRUE(n > 0 && n < (int)sizeof(buf));
    TEST_ASSERT_EQUAL_STRING(
        "{\"windowms\":1000,\"passes\":40,\"avgpassus\":2500,\"maxpassus\":9000,"
        "\"maxframes\":4,\"uplinks\":{\"right\":20,\"left\":33},"
        "\"downlinks\":{\"right\":6,\"left\":7}}",
        buf);
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_nothing_reported_before_the_first_window_closes);
    RUN_TEST(test_window_reports_passes_max_and_average);
    RUN_TEST(test_uplinks_downlinks_and_frames_count_per_window);
    RUN_TEST(test_next_window_starts_from_zero);
    RUN_TEST(test_pass_time_survives_micros_wraparound);
    RUN_TEST(test_average_of_an_empty_window_is_zero);
    RUN_TEST(test_json_has_every_field);
    return UNITY_END();
}
