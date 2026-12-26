/**
 * @file UltrasonicDriver.h
 * @brief Hardware abstraction driver for the HC-SR04P ultrasonic distance sensor.
 */

#pragma once

#include <cstdint>

/**
 * @class UltrasonicDriver
 * @brief Triggers ultrasonic pings and converts echo pulse width to centimeters.
 */
class UltrasonicDriver {
public:
    /**
     * @brief Constructs an UltrasonicDriver bound to specific GPIO pins.
     * @param trigPin   GPIO connected to the sensor TRIG pin.
     * @param echoPin   GPIO connected to the sensor ECHO pin.
     * @param timeoutUs Maximum echo wait time in microseconds (25 ms ~= 4.28 m).
     */
    UltrasonicDriver(uint8_t trigPin, uint8_t echoPin, uint32_t timeoutUs = 25000UL);

    /** @brief Configures GPIO directions and ensures TRIG starts LOW. */
    void begin();

    /**
     * @brief Performs a single distance measurement.
     *
     * Emits a 10 us trigger pulse and measures the duration of the returning
     * HIGH echo pulse. Callers should wait at least 60 ms between calls so
     * residual acoustic echoes decay.
     *
     * @return Measured distance in centimeters, or -1.0f if no echo arrived before timeout.
     */
    float measureDistanceCm() const;

private:
    static constexpr float kSoundSpeedCmPerUs = 0.0343f; ///< Speed of sound at ~20 C [cm/us].

    uint8_t trigPin_;
    uint8_t echoPin_;
    uint32_t timeoutUs_;
};