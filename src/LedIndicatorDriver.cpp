/**
 * @file LedIndicatorDriver.cpp
 * @brief Implementation of the 3-color traffic-light LED indicator driver.
 */

#include "LedIndicatorDriver.h"

#include <Arduino.h>

LedIndicatorDriver::LedIndicatorDriver(uint8_t redPin, uint8_t yellowPin, uint8_t greenPin)
    : redPin_(redPin), yellowPin_(yellowPin), greenPin_(greenPin) {}

void LedIndicatorDriver::begin() {
    pinMode(redPin_, OUTPUT);
    pinMode(yellowPin_, OUTPUT);
    pinMode(greenPin_, OUTPUT);
    turnOffAll();
}

void LedIndicatorDriver::apply(bool red, bool yellow, bool green) const {
    digitalWrite(redPin_, red ? HIGH : LOW);
    digitalWrite(yellowPin_, yellow ? HIGH : LOW);
    digitalWrite(greenPin_, green ? HIGH : LOW);
}

void LedIndicatorDriver::turnOffAll() const {
    apply(false, false, false);
}