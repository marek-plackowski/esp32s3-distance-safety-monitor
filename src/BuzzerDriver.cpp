/**
 * @file BuzzerDriver.cpp
 * @brief Implementation of the ESP32 LEDC passive buzzer driver.
 */

#include "BuzzerDriver.h"

#include <Arduino.h>

BuzzerDriver::BuzzerDriver(uint8_t pin, bool activeLow, uint8_t channel)
    : pin_(pin),
      activeLow_(activeLow),
      channel_(channel),
      isPlaying_(false),
      currentFreqHz_(0) {}

void BuzzerDriver::begin() {
    isPlaying_ = false;
    currentFreqHz_ = 0;
    pinMode(pin_, OUTPUT);
    digitalWrite(pin_, idleLevel());
}

void BuzzerDriver::apply(bool active, uint16_t freqHz) {
    if (!active || freqHz == 0) {
        if (isPlaying_) {
            stop();
        }
        return;
    }

    // Avoid reconfiguring LEDC on every loop iteration when tone is unchanged.
    if (isPlaying_ && currentFreqHz_ == freqHz) {
        return;
    }

    #if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    if (!isPlaying_) {
        ledcAttach(pin_, freqHz, 10);
    }
    ledcWriteTone(pin_, freqHz);
    #else
    if (!isPlaying_) {
        ledcSetup(channel_, freqHz, 10);
        ledcAttachPin(pin_, channel_);
    }
    ledcWriteTone(channel_, static_cast<double>(freqHz));
    #endif

    isPlaying_ = true;
    currentFreqHz_ = freqHz;
}

void BuzzerDriver::stop() {
    if (isPlaying_) {
    #if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
        ledcWriteTone(pin_, 0);
        ledcDetach(pin_);
    #else
        ledcWriteTone(channel_, 0.0);
        ledcDetachPin(pin_);
    #endif
    }

    // Force deterministic idle level (HIGH for active-LOW PNP modules).
    pinMode(pin_, OUTPUT);
    digitalWrite(pin_, idleLevel());

    isPlaying_ = false;
    currentFreqHz_ = 0;
}

uint8_t BuzzerDriver::idleLevel() const {
    return activeLow_ ? HIGH : LOW;
}