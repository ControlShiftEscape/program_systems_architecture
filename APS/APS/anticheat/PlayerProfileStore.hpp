// PlayerProfileStore.hpp
#pragma once

#include <map>
#include <string>

#include "PlayerProfile.hpp"
#include "ACAnalysisResult.hpp"

class PlayerProfileStore {
public:
    PlayerProfile& getOrCreateProfile(int playerId, double sessionStartTime) {
        auto it = profiles_.find(playerId);
        if (it == profiles_.end()) {
            auto result = profiles_.emplace(playerId, PlayerProfile(playerId, sessionStartTime));
            return result.first->second;
        }
        return it->second;
    }

    void processResult(const ACAnalysisResult& result) {
        auto it = profiles_.find(result.getPlayerId());
        if (it != profiles_.end()) {
            it->second.mergeResult(result);
        }
    }

    std::map<std::string, int> getStatistics() const {
        std::map<std::string, int> stats;
        stats["NORMAL"] = 0;
        stats["WARNING"] = 0;
        stats["BANNED"] = 0;

        for (const auto& pair : profiles_) {
            const PlayerProfile& profile = pair.second;
            switch (profile.getStatus()) {
            case PlayerState::NORMAL:  stats["NORMAL"]++;  break;
            case PlayerState::WARNING: stats["WARNING"]++; break;
            case PlayerState::BANNED:  stats["BANNED"]++;  break;
            }
        }
        return stats;
    }

    const PlayerProfile* getProfile(int playerId) const {
        auto it = profiles_.find(playerId);
        if (it != profiles_.end()) {
            return &(it->second);
        }
        return nullptr;
    }

    std::size_t size() const noexcept { return profiles_.size(); }

private:
    std::map<int, PlayerProfile> profiles_;
};