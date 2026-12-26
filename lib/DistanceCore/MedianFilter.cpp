/**
 * @file MedianFilter.cpp
 * @brief Implementation of the fixed-size sliding-window median filter.
 */

#include "MedianFilter.h"

MedianFilter::MedianFilter() : buffer_{}, head_(0), count_(0) {}

void MedianFilter::reset() {
    head_ = 0;
    count_ = 0;
}

void MedianFilter::addSample(float value) {
    buffer_[head_] = value;
    head_ = (head_ + 1) % kWindowSize;
    if (count_ < kWindowSize) {
        ++count_;
    }
}

bool MedianFilter::hasSamples() const {
    return count_ > 0;
}

size_t MedianFilter::count() const {
    return count_;
}

float MedianFilter::getMedian() const {
    if (count_ == 0) {
        return -1.0f;
    }

    // Copy active samples to a tiny stack buffer to preserve ring-buffer order.
    float sorted[kWindowSize];
    for (size_t i = 0; i < count_; ++i) {
        sorted[i] = buffer_[i];
    }

    // Insertion sort is optimal for small fixed windows (N = 5) with zero heap overhead.
    for (size_t i = 1; i < count_; ++i) {
        const float key = sorted[i];
        size_t j = i;
        while (j > 0 && sorted[j - 1] > key) {
            sorted[j] = sorted[j - 1];
            --j;
        }
        sorted[j] = key;
    }

    if ((count_ % 2) == 1) {
        return sorted[count_ / 2];
    }
    return 0.5f * (sorted[count_ / 2 - 1] + sorted[count_ / 2]);
}