/**
 * @file UltrasonicDriver.cpp
 * @brief Implementation of the HC-SR04P ultrasonic sensor driver.
 */

#include "UltrasonicDriver.h"

#include <Arduino.h>

UltrasonicDriver::UltrasonicDriver(uint8_t trigPin, uint8_t echoPin, uint32_t timeoutUs)
    : trigPin_(trigPin), echoPin_(echoPin), timeoutUs_(timeoutUs) {}

void UltrasonicDriver::begin() {
    pinMode(trigPin_, OUTPUT);
    pinMode(echoPin_, INPUT);
    digitalWrite(trigPin_, LOW);
}

float UltrasonicDriver::measureDistanceCm() const {
    // Ensure a clean LOW state before issuing the 10 us trigger pulse.
    digitalWrite(trigPin_, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin_, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin_, LOW);

    const unsigned long durationUs = pulseIn(echoPin_, HIGH, timeoutUs_);
    if (durationUs == 0UL) {
        return -1.0f;
    }

    // Divide by 2 because the acoustic wave travels to the target and back.
    return (static_cast<float>(durationUs) * kSoundSpeedCmPerUs) * 0.5f;
}