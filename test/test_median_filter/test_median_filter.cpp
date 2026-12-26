/**
 * @file test_median_filter.cpp
 * @brief Native host-side Unity unit tests for MedianFilter.
 *
 * Run this suite individually without ESP32 hardware via:
 *   pio test -e native -f test_median_filter
 */

#include <unity.h>

#include "MedianFilter.h"

void setUp(void) {}
void tearDown(void) {}

/** @brief Verifies empty sentinel output and median calculation while the window fills. */
void test_median_filter_empty_and_partial_window(void) {
    MedianFilter filter;
    TEST_ASSERT_FALSE(filter.hasSamples());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -1.0f, filter.getMedian());

    filter.addSample(20.0f);
    TEST_ASSERT_TRUE(filter.hasSamples());
    TEST_ASSERT_EQUAL_UINT32(1, filter.count());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 20.0f, filter.getMedian());

    // Even sample count -> average of the two middle elements.
    filter.addSample(10.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 15.0f, filter.getMedian());

    // Odd sample count -> middle element of {10, 20, 30}.
    filter.addSample(30.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 20.0f, filter.getMedian());
}

/** @brief Verifies that a single spurious ultrasonic outlier is completely rejected. */
void test_median_filter_rejects_ultrasonic_spikes(void) {
    MedianFilter filter;
    filter.addSample(12.0f);
    filter.addSample(12.2f);
    filter.addSample(350.0f); // Spurious reflection spike.
    filter.addSample(11.9f);
    filter.addSample(12.1f);

    TEST_ASSERT_EQUAL_UINT32(5, filter.count());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 12.1f, filter.getMedian());
}

/** @brief Verifies ring-buffer wrap-around overwrite and clean reset(). */
void test_median_filter_ring_buffer_overwrite_and_reset(void) {
    MedianFilter filter;
    for (int i = 0; i < 5; ++i) {
        filter.addSample(100.0f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.0f, filter.getMedian());

    // Overwriting 3 of 5 slots shifts the median immediately to 4.0 cm.
    filter.addSample(4.0f);
    filter.addSample(4.0f);
    filter.addSample(4.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 4.0f, filter.getMedian());

    filter.reset();
    TEST_ASSERT_FALSE(filter.hasSamples());
    TEST_ASSERT_EQUAL_UINT32(0, filter.count());
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    UNITY_BEGIN();
    RUN_TEST(test_median_filter_empty_and_partial_window);
    RUN_TEST(test_median_filter_rejects_ultrasonic_spikes);
    RUN_TEST(test_median_filter_ring_buffer_overwrite_and_reset);
    return UNITY_END();
}