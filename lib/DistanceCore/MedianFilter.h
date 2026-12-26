/**
 * @file MedianFilter.h
 * @brief Fixed-size sliding-window median filter for noisy sensor readings.
 *
 * Designed for hardware-independent embedded use (no <Arduino.h> dependency
 * and zero dynamic heap allocation). Ideal for suppressing spurious spikes
 * returned by ultrasonic sensors such as the HC-SR04P.
 */

#pragma once

#include <cstddef>

/**
 * @class MedianFilter
 * @brief Sliding-window median filter backed by a static ring buffer.
 *
 * Maintains up to @ref kWindowSize most recent samples on the stack and
 * computes their median on demand without mutating sample insertion order.
 */
class MedianFilter {
public:
    /** @brief Number of samples retained in the sliding window. */
    static constexpr size_t kWindowSize = 5;

    /** @brief Constructs an empty median filter. */
    MedianFilter();

    /** @brief Clears all stored samples and resets the ring buffer state. */
    void reset();

    /**
     * @brief Inserts a new measurement into the sliding window.
     *
     * When the window is full, the oldest sample is overwritten.
     *
     * @param value Measured value to add (callers should filter out timeout
     *              sentinels such as -1.0f before pushing samples).
     */
    void addSample(float value);

    /**
     * @brief Checks whether at least one sample is stored in the filter.
     * @return True if one or more samples have been added since construction or reset.
     */
    bool hasSamples() const;

    /**
     * @brief Returns the number of valid samples currently stored.
     * @return Sample count in the range [0, @ref kWindowSize].
     */
    size_t count() const;

    /**
     * @brief Computes the median of the currently stored samples.
     *
     * For an odd sample count, returns the middle sorted value; for an even
     * count, returns the arithmetic mean of the two middle sorted values.
     *
     * @return Filtered median value, or -1.0f if the buffer is empty.
     */
    float getMedian() const;

private:
    float buffer_[kWindowSize]; ///< Circular storage for raw samples.
    size_t head_;               ///< Next write index in @ref buffer_.
    size_t count_;              ///< Number of populated elements (<= kWindowSize).
};