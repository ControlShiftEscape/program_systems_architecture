#pragma once

#include <memory>
#include <string>

#include "../RequestHandler.hpp"
#include "../Request.hpp"
#include "TelemetryAnalyzer.hpp"
#include "PlayerProfileStore.hpp"
#include "TelemetryData.hpp"
#include "../Logger/LogSystem.hpp"

class AntiCheatHandler : public RequestHandler {
public:
    AntiCheatHandler(TelemetryAnalyzer& analyzer,
        PlayerProfileStore& store,
        Logger& logger)
        : analyzer_(analyzer),
        store_(store),
        logger_(logger) {
    }

    void onServed(const Request& req, double finishTime) override {
        // 1. Извлекаем телеметрию из Payload
        const Payload& payload = req.getPayload();
        const TelemetryData* telemetry = dynamic_cast<const TelemetryData*>(&payload);

        if (!telemetry) {

            return;
        }

        // 2. Анализируем телеметрию
        ACAnalysisResult result = analyzer_.analyze(*telemetry);

        // 3. Убеждаемся, что профиль игрока существует (создаём, если нужно)
        PlayerProfile& profile = store_.getOrCreateProfile(
            result.getPlayerId(),
            req.getGenerationTime()
        );

        // Запоминаем статус ДО обновления, чтобы увидеть смену
        PlayerState stateBefore = profile.getStatus();

        // 4. Сливаем результат в профиль (затухание + накопление + смена статуса)
        profile.mergeResult(result);

        // 5. Логируем, если статус изменился
        PlayerState stateAfter = profile.getStatus();
        if (stateBefore != stateAfter) {
            std::string stateName = stateToString(stateAfter);

        }


    }

private:
    static std::string stateToString(PlayerState state) {
        switch (state) {
        case PlayerState::NORMAL:  return "NORMAL";
        case PlayerState::WARNING: return "WARNING";
        case PlayerState::BANNED:  return "BANNED";
        default:                   return "UNKNOWN";
        }
    }

    TelemetryAnalyzer& analyzer_;
    PlayerProfileStore& store_;
    Logger& logger_;
};