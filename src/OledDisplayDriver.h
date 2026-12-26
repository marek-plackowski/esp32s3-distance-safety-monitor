/**
 * @file OledDisplayDriver.h
 * @brief Graphical UI driver for the 1.3" 128x64 SSD1306 I2C OLED display.
 */

#pragma once

#include <U8g2lib.h>
#include <cstdint>

#include "SafetyMonitor.h"

/**
 * @class OledDisplayDriver
 * @brief Renders live distance telemetry, safety zone banners, and a proximity bar.
 *
 * Uses a full framebuffer via U8g2 over hardware I2C clocked at a configurable
 * frequency (default 100 kHz for breadboard stability) for flicker-free updates.
 */
class OledDisplayDriver {
public:
    /**
     * @brief Constructs the OLED display driver.
     * @param sdaPin     GPIO connected to OLED SDA.
     * @param sclPin     GPIO connected to OLED SCL (labeled SCK on module).
     * @param i2cClockHz Hardware I2C bus clock in Hz (default 100 kHz).
     */
    OledDisplayDriver(uint8_t sdaPin, uint8_t sclPin, uint32_t i2cClockHz = 100000UL);

    /** @brief Initializes I2C, configures the SSD1306 controller, and shows a boot screen. */
    void begin();

    /**
     * @brief Renders the main safety monitor screen from the current output snapshot.
     * @param outputs     Current zone, filtered distance, and alert state.
     * @param flashInvert Toggles inverted/outlined banner style when in DANGER zone.
     */
    void render(const MonitorOutputs& outputs, bool flashInvert = false);

private:
    static constexpr float kBarMinDistanceCm = 2.0f;  ///< Full-bar distance [cm].
    static constexpr float kBarMaxDistanceCm = 30.0f; ///< Empty-bar distance [cm].

    void drawBanner(SafetyZone zone, bool flashInvert);
    void drawDistance(const MonitorOutputs& outputs);
    void drawProximityBar(const MonitorOutputs& outputs);
    void drawStatusMessage(SafetyZone zone);
    void drawCenteredStr(uint8_t y, const char* text);

    U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2_;
    uint32_t i2cClockHz_;
};