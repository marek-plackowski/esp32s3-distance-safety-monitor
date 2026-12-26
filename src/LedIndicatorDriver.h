/**
 * @file LedIndicatorDriver.h
 * @brief Hardware abstraction driver for the 3-color traffic-light LED indicator.
 */

#pragma once

#include <cstdint>

/**
 * @class LedIndicatorDriver
 * @brief Controls red, yellow, and green zone indicator LEDs.
 */
class LedIndicatorDriver {
public:
    /**
     * @brief Constructs the LED indicator driver.
     * @param redPin    GPIO connected to the red LED (DANGER).
     * @param yellowPin GPIO connected to the yellow LED (WARNING).
     * @param greenPin  GPIO connected to the green LED (SAFE).
     */
    LedIndicatorDriver(uint8_t redPin, uint8_t yellowPin, uint8_t greenPin);

    /** @brief Configures all LED pins as outputs and turns them off. */
    void begin();

    /**
     * @brief Applies the desired ON/OFF state to all three LEDs.
     * @param red    True to illuminate the red LED.
     * @param yellow True to illuminate the yellow LED.
     * @param green  True to illuminate the green LED.
     */
    void apply(bool red, bool yellow, bool green) const;

    /** @brief Turns off all indicator LEDs. */
    void turnOffAll() const;

private:
    uint8_t redPin_;
    uint8_t yellowPin_;
    uint8_t greenPin_;
};