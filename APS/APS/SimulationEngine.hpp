// SimulationEngine.hpp
#pragma once

#include <vector>
#include <memory>
#include <functional>
#include <string>

#include "Source.hpp"
#include "Device.hpp"
#include "RingBuffer.hpp"
#include "DispatcherPlacement.hpp"
#include "DispatcherSelection.hpp"
#include "EventScheduler.hpp"
#include "anticheat/AntiCheatHandler.hpp"
#include "Event.hpp"
#include "Logger/LogSystem.hpp"
#include "Config.hpp"

class SimulationEngine {
public:
    SimulationEngine(EventScheduler& scheduler,
        Logger& logger,
        DispatcherPlacement& dp,
        DispatcherSelection& dv,
        std::vector<std::reference_wrapper<Source>>& sources,
        std::vector<std::reference_wrapper<Device>>& devices,
        double maxSimTime,
        int& requestCounter)
        : scheduler_(scheduler),
        logger_(logger),
        dp_(dp),
        dv_(dv),
        sources_(sources),
        devices_(devices),
        currentTime_(0.0),
        requestCounter_(requestCounter),
        MAX_SIM_TIME(maxSimTime) {
    }

    void initialize() {
        for (auto& sourceRef : sources_) {
            Source& source = sourceRef.get();

            double interval = source.generateNextInterval();
            double firstTime = interval;

            auto req = source.generateRequest(firstTime);
            auto event = std::make_unique<ArrivalEvent>(firstTime, source.getId(), std::move(req));

            scheduler_.schedule(std::move(event));
        }

    }

    void run() {
        resetSimulation();
        initialize();
        

        while (!scheduler_.isEmpty()) {
            auto event = scheduler_.getNextEvent();
            if (!event) break;

            currentTime_ = event->getTime();

            if (currentTime_ >= MAX_SIM_TIME && event->getType() == EventType::ARRIVAL) {
                logger_.log(LogType::EVENT,
                    Log(currentTime_, "Time limit reached. Ignoring ARRIVAL event."));
                continue;
            }

            event->handle(*this);

            if (Config::getInstance().isStepByStep()) {
                std::cout << "\n[PAUSED] Press Enter to continue to next event...";
                std::cin.get();
            }
        }

        printFinalStatistics();
    }

    void processArrival(int sourceId, std::unique_ptr<Request> req) {
        logger_.skipLine();
        logger_.logClearString("-----ARRIVAL EVENT-----");
        // Проверяем, не достигли ли мы лимита времени
        if (currentTime_ >= MAX_SIM_TIME) {
            logger_.log(LogType::EVENT,
                Log(currentTime_, "Simulation time limit reached. Rejecting arrival from source " +
                    std::to_string(sourceId)));
            return;
        }

        logger_.log(LogType::EVENT,
            Log(currentTime_, "Request ID=" + std::to_string(req->getId()) +
                " arrived from Source " + std::to_string(sourceId)));

        // 1. Отдаем заявку Диспетчеру Постановки
        dp_.handleNewRequest(std::move(req), currentTime_);


        if (requestCounter_ <= Config::getInstance().getMaxTotalRequests()) {
            auto& source = getSourceById(sourceId);
            double nextInterval = source.generateNextInterval();
            double nextTime = currentTime_ + nextInterval;

            auto nextReq = source.generateRequest(nextTime);
            auto nextEvent = std::make_unique<ArrivalEvent>(nextTime, sourceId, std::move(nextReq));

            int eventType = static_cast<int>(nextEvent->getType());

            scheduler_.schedule(std::move(nextEvent));
        }
 
    }

    void processServiceEnd(int deviceId) {
    
        logger_.skipLine();
        logger_.logClearString("-----SERVICE END-----");
        auto& device = getDeviceById(deviceId);
        device.finish(currentTime_);

        dv_.handleDeviceFree(device, currentTime_);
    }

    double getCurrentTime() const noexcept { return currentTime_; }

    void setMaxRequests(int maxRequests) {
        Config::getInstance().setMaxTotalRequests(maxRequests);
    }

    void resetSimulation() {
        scheduler_.clear();
        currentTime_ = 0.0;
        requestCounter_ = 1;

        for (auto& deviceRef : devices_) {
            deviceRef.get().reset();
        }
    }

private:
    Source& getSourceById(int id) {
        for (auto& sourceRef : sources_) {
            if (sourceRef.get().getId() == id) {
                return sourceRef.get();
            }
        }
        throw std::runtime_error("Source not found: " + std::to_string(id));
    }

    Device& getDeviceById(int id) {
        for (auto& deviceRef : devices_) {
            if (deviceRef.get().getId() == id) {
                return deviceRef.get();
            }
        }
        throw std::runtime_error("Device not found: " + std::to_string(id));
    }

    void printFinalStatistics() {
        logger_.log(LogType::STATISTICS,
            Log(currentTime_, "Simulation completed. Final time: " +
                std::to_string(currentTime_)));

        double totalBusyTime = 0.0;
        for (auto& deviceRef : devices_) {
            totalBusyTime += deviceRef.get().getBusyTime();
        }

        logger_.log(LogType::STATISTICS,
            Log(currentTime_, "Total busy time across all devices: " +
                std::to_string(totalBusyTime)));

        Statistics::getInstance().printTables(currentTime_);
    }

    EventScheduler& scheduler_;
    Logger& logger_;
    DispatcherPlacement& dp_;
    DispatcherSelection& dv_;

    std::vector<std::reference_wrapper<Source>>& sources_;
    std::vector<std::reference_wrapper<Device>>& devices_;

    double currentTime_;
    int& requestCounter_;
    const double MAX_SIM_TIME;
};