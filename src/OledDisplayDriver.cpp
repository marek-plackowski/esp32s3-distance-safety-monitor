/**
 * @file OledDisplayDriver.cpp
 * @brief Implementation of the 128x64 SSD1306 OLED UI renderer.
 */

#include "OledDisplayDriver.h"

#include <cstdio>

OledDisplayDriver::OledDisplayDriver(uint8_t sdaPin, uint8_t sclPin, uint32_t i2cClockHz)
    : u8g2_(U8G2_R0, U8X8_PIN_NONE, sclPin, sdaPin),
      i2cClockHz_(i2cClockHz) {}

void OledDisplayDriver::begin() {
    // Configure safe I2C speed before U8g2 initializes Wire internally.
    u8g2_.setBusClock(i2cClockHz_);
    u8g2_.begin();

    // Brief startup splash screen.
    u8g2_.clearBuffer();
    u8g2_.drawFrame(0, 0, 128, 64);
    u8g2_.setFont(u8g2_font_7x13B_tr);
    drawCenteredStr(28, "DISTANCE MONITOR");
    u8g2_.setFont(u8g2_font_6x10_tr);
    drawCenteredStr(46, "ESP32-S3 Initializing");
    u8g2_.sendBuffer();
}

void OledDisplayDriver::render(const MonitorOutputs& outputs, bool flashInvert) {
    u8g2_.clearBuffer();

    drawBanner(outputs.zone, flashInvert);
    drawDistance(outputs);
    drawProximityBar(outputs);
    drawStatusMessage(outputs.zone);

    u8g2_.sendBuffer();
}

void OledDisplayDriver::drawBanner(SafetyZone zone, bool flashInvert) {
    u8g2_.setFont(u8g2_font_7x13B_tr);

    switch (zone) {
        case SafetyZone::DANGER:
            if (flashInvert) {
                u8g2_.drawBox(0, 0, 128, 15);
                u8g2_.setDrawColor(0);
                drawCenteredStr(11, "!!! DANGER !!!");
                u8g2_.setDrawColor(1);
            } else {
                u8g2_.drawFrame(0, 0, 128, 15);
                drawCenteredStr(11, "!!! DANGER !!!");
            }
            break;

        case SafetyZone::WARNING:
            u8g2_.drawBox(0, 0, 128, 15);
            u8g2_.setDrawColor(0);
            drawCenteredStr(11, "! WARNING !");
            u8g2_.setDrawColor(1);
            break;

        case SafetyZone::SAFE:
            drawCenteredStr(11, "SAFE DISTANCE");
            u8g2_.drawHLine(0, 14, 128);
            break;

        case SafetyZone::OUT_OF_RANGE:
        default:
            drawCenteredStr(11, "OUT OF RANGE");
            u8g2_.drawHLine(0, 14, 128);
            break;
    }
}

void OledDisplayDriver::drawDistance(const MonitorOutputs& outputs) {
    char buf[20];
    if (outputs.zone == SafetyZone::OUT_OF_RANGE || outputs.distanceCm < 0.0f) {
        snprintf(buf, sizeof(buf), "--- cm");
    } else {
        snprintf(buf, sizeof(buf), "%.1f cm", outputs.distanceCm);
    }

    u8g2_.setFont(u8g2_font_helvB18_tr);
    drawCenteredStr(37, buf);
}

void OledDisplayDriver::drawProximityBar(const MonitorOutputs& outputs) {
    constexpr uint8_t kFrameX = 4;
    constexpr uint8_t kFrameY = 42;
    constexpr uint8_t kFrameW = 120;
    constexpr uint8_t kFrameH = 8;
    constexpr uint8_t kInnerMaxW = kFrameW - 4;

    u8g2_.drawFrame(kFrameX, kFrameY, kFrameW, kFrameH);

    if (outputs.zone == SafetyZone::OUT_OF_RANGE || outputs.distanceCm < 0.0f) {
        return;
    }

    float clamped = outputs.distanceCm;
    if (clamped < kBarMinDistanceCm) {
        clamped = kBarMinDistanceCm;
    } else if (clamped > kBarMaxDistanceCm) {
        clamped = kBarMaxDistanceCm;
    }

    // Closer obstacle -> higher fill ratio (1.0 at <= 2 cm, 0.0 at >= 30 cm).
    const float ratio = (kBarMaxDistanceCm - clamped) / (kBarMaxDistanceCm - kBarMinDistanceCm);
    const uint8_t fillW = static_cast<uint8_t>(ratio * static_cast<float>(kInnerMaxW) + 0.5f);

    if (fillW > 0) {
        u8g2_.drawBox(kFrameX + 2, kFrameY + 2, fillW, kFrameH - 4);
    }
}

void OledDisplayDriver::drawStatusMessage(SafetyZone zone) {
    u8g2_.setFont(u8g2_font_6x10_tr);

    switch (zone) {
        case SafetyZone::SAFE:
            drawCenteredStr(61, "Clear - No hazard");
            break;
        case SafetyZone::WARNING:
            drawCenteredStr(61, "Too close - Caution");
            break;
        case SafetyZone::DANGER:
            drawCenteredStr(61, "STOP! Critical zone");
            break;
        case SafetyZone::OUT_OF_RANGE:
        default:
            drawCenteredStr(61, "Waiting for echo...");
            break;
    }
}

void OledDisplayDriver::drawCenteredStr(uint8_t y, const char* text) {
    const uint16_t width = u8g2_.getStrWidth(text);
    const uint8_t x = (width < 128U) ? static_cast<uint8_t>((128U - width) / 2U) : 0U;
    u8g2_.drawStr(x, y, text);
}