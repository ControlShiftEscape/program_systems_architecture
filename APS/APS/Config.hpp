// Config.hpp
#pragma once

#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

#include "Source.hpp"
#include "Device.hpp"
#include "anticheat/ACContext.hpp"
#include "anticheat/TelemetryEmulator.hpp"
#include "anticheat/AntiCheatHandler.hpp"
#include "EventScheduler.hpp"
#include "Logger/LogSystem.hpp"

class Config {
public:
    Config(const Config&) = delete;
    Config& operator=(const Config&) = delete;

    static Config& getInstance() {
        static Config instance;
        return instance;
    }

    // Геттеры и сеттеры
    double getMaxSimTime() const { return maxSimTime_; }
    int getBufferSize() const { return bufferSize_; }
    bool isStepByStep() const { return isStepByStep_; }
    int getMaxTotalRequests() const { return maxTotalRequests_; }

    void setMaxSimTime(double time) { maxSimTime_ = time; }
    void setBufferSize(int size) { bufferSize_ = size; }
    void setStepByStep(bool val) { isStepByStep_ = val; }
    void setMaxTotalRequests(int val) { maxTotalRequests_ = val; }

    double getTotalLambda() const {
        double sum = 0.0;
        for (double l : sourceLambdas_) sum += l;
        return sum;
    }

    void loadFromFile(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            std::cerr << "Error: Cannot open config file: " << filename << "\n";
            return;
        }

        std::string line;
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#') continue;

            std::istringstream iss(line);
            std::string key;
            iss >> key;

            if (key == "maxSimTime") iss >> maxSimTime_;
            else if (key == "bufferSize") iss >> bufferSize_;
            else if (key == "maxRequests") iss >> maxTotalRequests_;
            else if (key == "stepByStep") {
                std::string val; iss >> val;
                isStepByStep_ = (val == "true" || val == "1");
            }
            else if (key == "source") {
                double lambda, cheat;
                iss >> lambda >> cheat;
                sourceLambdas_.push_back(lambda);
                sourceCheats_.push_back(cheat);
            }
            else if (key == "device") {
                double mu;
                iss >> mu;
                deviceMus_.push_back(mu);
            }
            else if (key == "deviceCost") iss >> deviceCost_;
            else if (key == "bufferSlotCost") iss >> bufferSlotCost_;
            else if (key == "processedReward") iss >> processedReward_;
            else if (key == "rejectedPenalty") iss >> rejectedPenalty_;
            else if (key == "timePenalty") iss >> timePenalty_;
        }
    }

    void populateSimulation(
        std::vector<Source>& sources,
        std::vector<ACContext>& contexts,
        std::vector<Device>& devices,
        TelemetryEmulator& emulator,
        EventScheduler& scheduler,
        AntiCheatHandler& handler,
        Logger& logger,
        int& requestIdCounter
    ) {
        sources.clear(); contexts.clear(); devices.clear();

        contexts.reserve(sourceLambdas_.size());
        sources.reserve(sourceLambdas_.size());
        devices.reserve(deviceMus_.size());

        for (size_t i = 0; i < sourceLambdas_.size(); ++i) {
            contexts.emplace_back(static_cast<int>(i) + 1, sourceCheats_[i], 0.0);
            sources.emplace_back(static_cast<int>(i) + 1, sourceLambdas_[i], emulator, contexts.back(), requestIdCounter);
        }

        for (size_t i = 0; i < deviceMus_.size(); ++i) {
            devices.emplace_back(static_cast<int>(i) + 1, deviceMus_[i], scheduler, handler, logger);
        }


    }

    void reset() {
        maxSimTime_ = 100.0;
        bufferSize_ = 10;
        maxTotalRequests_ = 100;
        isStepByStep_ = false;
        sourceLambdas_.clear();
        sourceCheats_.clear();
        deviceMus_.clear();

        deviceCost_ = 55000.0;
        bufferSlotCost_ = 10000.0;
        processedReward_ = 500.0;
        rejectedPenalty_ = 500.0;
        timePenalty_ = 2.0;
    }

    double getDeviceCost() const { return deviceCost_; }
    double getBufferSlotCost() const { return bufferSlotCost_; }
    double getProcessedReward() const { return processedReward_; }
    double getRejectedPenalty() const { return rejectedPenalty_; }
    double getTimePenalty() const { return timePenalty_; }

    int getNumDevices() const { return static_cast<int>(deviceMus_.size()); }

private:
    Config() = default;

    double maxSimTime_ = 100.0;
    int bufferSize_ = 10;
    int maxTotalRequests_ = 100;
    bool isStepByStep_ = false;

    double deviceCost_ = 55000.0;
    double bufferSlotCost_ = 10000.0;
    double processedReward_ = 500.0;
    double rejectedPenalty_ = 500.0;
    double timePenalty_ = 2.0;

    std::vector<double> sourceLambdas_;
    std::vector<double> sourceCheats_;
    std::vector<double> deviceMus_;
};