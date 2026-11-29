// LogSystem.hpp
#pragma once

#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "LogType.hpp" // Твой enum с EVENT, GENERATION и т.д.

class Log {
public:
    Log(double date, std::string logContent)
        : date_(date), logContent_(std::move(logContent)) {
    }

    const std::string& getLogContent() const { return logContent_; }
    double getLogDate() const { return date_; }

private:
    double date_;
    std::string logContent_;
};

class Logger {
public:
    void log(LogType type, const Log& log) {

        logs_[type].push_back(log);

        if (!isAutoLogTurnedOn) return;
        std::cout << "[" << log.getLogDate() << "] [" << toString(type) << "] "
            << log.getLogContent() << "\n";
    }

    const std::vector<Log>& getLogs(LogType type) const {
        static const std::vector<Log> empty;
        auto it = logs_.find(type);
        return it != logs_.end() ? it->second : empty;
    }

    void clear() {
        logs_.clear();
    }

    void printAll() const {
        std::cout << "\n========== FINAL LOGS DUMP ==========\n";
        for (const auto& pair : logs_) {
            LogType type = pair.first;
            const std::vector<Log>& entries = pair.second;

            std::cout << "--- " << toString(type) << " (" << entries.size() << ") ---\n";
            for (const auto& entry : entries) {
                std::cout << "  [" << entry.getLogDate() << "] "
                    << entry.getLogContent() << '\n';
            }
        }
        std::cout << "=======================================\n";
    }

    void skipLine() {
        if (!isAutoLogTurnedOn) return;
        std::cout << "\n";
    }

    void logClearString(const std::string& str = "") const {
        if (!isAutoLogTurnedOn) return;
        std::cout << str << "\n";
    }

    void turnAutoLog(bool isTurnedOn) {
        isAutoLogTurnedOn = isTurnedOn;
    }

private:
    // Добавил этот метод, так как он использовался в printAll, но не был объявлен
    std::string toString(LogType type) const {
        switch (type) {
        case LogType::EVENT:          return "EVENT";
        case LogType::GENERATION:     return "GENERATION";
        case LogType::BUFFER_WRITE:   return "BUFFER_WRITE";
        case LogType::BUFFER_READ:    return "BUFFER_READ";
        case LogType::REJECTION:      return "REJECTION";
        case LogType::SERVICE_START:  return "SERVICE_START";
        case LogType::SERVICE_END:    return "SERVICE_END";
        case LogType::STATE:          return "STATE";
        case LogType::STATISTICS:     return "STATISTICS";
        default:                      return "UNKNOWN";
        }
    }

    std::map<LogType, std::vector<Log>> logs_;

    bool isAutoLogTurnedOn = true;
};