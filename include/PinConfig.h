/**
 * @file PinConfig.h
 * @brief Central hardware pinout and bus configuration for ESP32-S3-DevKitC-1.
 */

#pragma once

#include <cstdint>

namespace PinConfig {

    // Traffic-light LED indicator module (active-HIGH)
    constexpr uint8_t LED_RED    = 4; ///< Red LED pin (DANGER zone).
    constexpr uint8_t LED_YELLOW = 5; ///< Yellow LED pin (WARNING zone).
    constexpr uint8_t LED_GREEN  = 6; ///< Green LED pin (SAFE zone).

    // 1.3" SSD1306 OLED display (Hardware I2C)
    constexpr uint8_t OLED_SDA = 8; ///< I2C data line.
    constexpr uint8_t OLED_SCL = 9; ///< I2C clock line (labeled SCK on module).

    // Reduced to 100 kHz for reliable transmission over breadboard jumper wires.
    constexpr uint32_t OLED_I2C_CLOCK_HZ = 100000UL;

    // HC-SR04P wide-voltage ultrasonic sensor (powered safely from 3.3 V)
    constexpr uint8_t ULTRASONIC_TRIG = 15; ///< Trigger pulse output (10 us).
    constexpr uint8_t ULTRASONIC_ECHO = 16; ///< Echo pulse width input.

    // Passive buzzer module MH-FMD (PNP transistor, active-LOW: HIGH = silent)
    constexpr uint8_t BUZZER_SIG = 17; ///< PWM control signal pin (I/O).

} // namespace PinConfig