// TelemetryAnalyzer.hpp
#pragma once

#include <string>

#include "ACAnalysisResult.hpp"
#include "TelemetryData.hpp"

class TelemetryAnalyzer {
public:
    ACAnalysisResult analyze(const TelemetryData& data) const {
        double score = 0.0;
        std::string reason;

        // --- Анализ скорости ---
        if (data.getMaxSpeed100ms() > kSpeedCheaterThreshold) {
            score += 0.5;
            reason += "Cheat speed. ";
        }
        else if (data.getMaxSpeed100ms() > kSpeedSuspiciousThreshold) {
            score += 0.25;
            reason += "Suspicious speed. ";
        }

        // --- Анализ джиттера прицела ---
        if (data.getAimJitterScore() > kJitterCheaterThreshold) {
            score += 0.5;
            reason += "Cheat aim. ";
        }
        else if (data.getAimJitterScore() > kJitterSuspiciousThreshold) {
            score += 0.25;
            reason += "Suspicious aim. ";
        }

        if (reason.empty()) {
            reason = "Normal behavior";
        }

        return ACAnalysisResult(
            data.getPlayerId(),
            score,
            reason,
            data.getTimestamp()
        );
    }

private:
    // Пороги для скорости (между 5.0, 10.0 и 500.0)
    static constexpr double kSpeedSuspiciousThreshold = 7.0;
    static constexpr double kSpeedCheaterThreshold = 100.0;

    // Пороги для джиттера (между 0.1, 0.5 и 0.95)
    static constexpr double kJitterSuspiciousThreshold = 0.3;
    static constexpr double kJitterCheaterThreshold = 0.7;
};