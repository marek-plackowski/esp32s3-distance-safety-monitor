/**
 * @file SafetyMonitor.cpp
 * @brief Implementation of proximity zone classification and buzzer scheduling.
 */

#include "SafetyMonitor.h"

SafetyMonitor::SafetyMonitor(const SafetyConfig& config)
    : config_(config),
      currentZone_(SafetyZone::OUT_OF_RANGE),
      lastDistanceCm_(-1.0f),
      buzzerOn_(false),
      buzzerPhaseStartMs_(0) {}

void SafetyMonitor::begin(uint32_t nowMs) {
    currentZone_ = SafetyZone::OUT_OF_RANGE;
    lastDistanceCm_ = -1.0f;
    buzzerOn_ = false;
    buzzerPhaseStartMs_ = nowMs;
}

void SafetyMonitor::updateDistance(float distanceCm, uint32_t nowMs) {
    const SafetyZone nextZone = evaluateZone(distanceCm);

    if (nextZone == SafetyZone::OUT_OF_RANGE) {
        lastDistanceCm_ = -1.0f;
    } else {
        lastDistanceCm_ = distanceCm;
    }

    if (nextZone != currentZone_) {
        currentZone_ = nextZone;
        buzzerPhaseStartMs_ = nowMs;
        // Trigger acoustic and visual feedback immediately when escalating into an alert zone.
        buzzerOn_ = (currentZone_ == SafetyZone::WARNING || currentZone_ == SafetyZone::DANGER);
    } else {
        tick(nowMs);
    }
}

void SafetyMonitor::tick(uint32_t nowMs) {
    if (currentZone_ != SafetyZone::WARNING && currentZone_ != SafetyZone::DANGER) {
        buzzerOn_ = false;
        return;
    }

    const uint32_t onDurationMs =
        (currentZone_ == SafetyZone::DANGER) ? config_.dangerOnMs : config_.warningOnMs;
    const uint32_t offDurationMs =
        (currentZone_ == SafetyZone::DANGER) ? config_.dangerOffMs : config_.warningOffMs;

    // Unsigned modular subtraction handles uint32_t millis() wrap-around cleanly.
    const uint32_t elapsedMs = nowMs - buzzerPhaseStartMs_;

    if (buzzerOn_ && elapsedMs >= onDurationMs) {
        buzzerOn_ = false;
        buzzerPhaseStartMs_ = nowMs;
    } else if (!buzzerOn_ && elapsedMs >= offDurationMs) {
        buzzerOn_ = true;
        buzzerPhaseStartMs_ = nowMs;
    }
}

SafetyZone SafetyMonitor::getZone() const {
    return currentZone_;
}

MonitorOutputs SafetyMonitor::getOutputs() const {
    MonitorOutputs out{};
    out.zone         = currentZone_;
    out.distanceCm   = lastDistanceCm_;
    out.ledRed       = (currentZone_ == SafetyZone::DANGER) && buzzerOn_;
    out.ledYellow    = (currentZone_ == SafetyZone::WARNING) && buzzerOn_;
    out.ledGreen     = (currentZone_ == SafetyZone::SAFE);
    out.buzzerActive = buzzerOn_;

    if (buzzerOn_) {
        out.buzzerFreqHz =
            (currentZone_ == SafetyZone::DANGER) ? config_.dangerFreqHz : config_.warningFreqHz;
    } else {
        out.buzzerFreqHz = 0;
    }

    return out;
}

const char* SafetyMonitor::zoneToString(SafetyZone zone) {
    switch (zone) {
        case SafetyZone::SAFE:         return "SAFE";
        case SafetyZone::WARNING:      return "WARNING";
        case SafetyZone::DANGER:       return "DANGER";
        case SafetyZone::OUT_OF_RANGE: return "OUT_OF_RANGE";
        default:                       return "UNKNOWN";
    }
}

SafetyZone SafetyMonitor::evaluateZone(float distanceCm) const {
    // Rejects negative timeout sentinels, out-of-spec distances, and NaN values.
    if (!(distanceCm >= 0.0f && distanceCm <= config_.maxValidDistanceCm)) {
        return SafetyZone::OUT_OF_RANGE;
    }

    switch (currentZone_) {
        case SafetyZone::DANGER:
            // Allow jumping straight to SAFE if obstacle moves away quickly.
            if (distanceCm > config_.warningThresholdCm + config_.hysteresisCm) {
                return SafetyZone::SAFE;
            }
            // De-escalate to WARNING only after clearing the danger hysteresis band.
            if (distanceCm >= config_.dangerThresholdCm + config_.hysteresisCm) {
                return SafetyZone::WARNING;
            }
            return SafetyZone::DANGER;

        case SafetyZone::WARNING:
            // Escalate immediately when breaching the lower danger threshold.
            if (distanceCm < config_.dangerThresholdCm) {
                return SafetyZone::DANGER;
            }
            // De-escalate to SAFE only after clearing the warning hysteresis band.
            if (distanceCm > config_.warningThresholdCm + config_.hysteresisCm) {
                return SafetyZone::SAFE;
            }
            return SafetyZone::WARNING;

        case SafetyZone::SAFE:
        case SafetyZone::OUT_OF_RANGE:
        default:
            if (distanceCm < config_.dangerThresholdCm) {
                return SafetyZone::DANGER;
            }
            if (distanceCm <= config_.warningThresholdCm) {
                return SafetyZone::WARNING;
            }
            return SafetyZone::SAFE;
    }
}