// DispatcherSelection.hpp
#pragma once

#include <memory>
#include <vector>
#include <string>
#include <functional>

#include "Request.hpp"
#include "Device.hpp"
#include "RingBuffer.hpp"
#include "EventScheduler.hpp"
#include "Logger/LogSystem.hpp"

class DispatcherSelection {
public:
    DispatcherSelection(EventScheduler& scheduler, Logger& logger,
        RingBuffer& buffer, std::vector<std::reference_wrapper<Device>>& devices)
        : scheduler_(scheduler),
        logger_(logger),
        buffer_(buffer),
        devices_(devices) {
    }

    // ¬ызываетс€ из ServiceEndEvent::handle() через SimulationEngine
    // device - это тот самый прибор, который только что освободилс€
    void handleDeviceFree(Device& device, double currentTime) {

        if (buffer_.isEmpty()) {
            logger_.log(LogType::EVENT,
                Log(currentTime, "Device " + std::to_string(device.getId()) +
                    " is free, buffer is empty. Waiting for next request."));
            return;
        }

        auto req = buffer_.readNext();

        if (req) {
            int reqId = req->getId();

            logger_.log(LogType::BUFFER_READ,
                Log(currentTime, "Device " + std::to_string(device.getId()) + " is free. Request ID = " + std::to_string(reqId) +
                    " taken from buffer for Device " + std::to_string(device.getId())));
            logger_.log(LogType::STATE,
                Log(currentTime, buffer_.getSnapshot()));

            device.start(std::move(req), currentTime);

            logger_.log(LogType::EVENT,
                Log(currentTime, "Request ID=" + std::to_string(reqId) +
                    " assigned to Device " + std::to_string(device.getId())));
            logger_.log(LogType::STATE,
                Log(currentTime, getDevicesSnapshot()));
        }
    }

    std::string getDevicesSnapshot() const {
        std::string snapshot = "Devices (";
        for (size_t i = 0; i < devices_.size(); ++i) {
            const Device& dev = devices_[i].get();
            if (i > 0) snapshot += ", ";

            snapshot += "D" + std::to_string(dev.getId()) + ": ";
            if (dev.isFree()) {
                snapshot += "free";
            }
            else {
                snapshot += "busy(Req=" + std::to_string(dev.getCurrentRequestId()) + ")";
            }
        }
        snapshot += ")";
        return snapshot;
    }

private:
    EventScheduler& scheduler_;
    Logger& logger_;
    RingBuffer& buffer_;
    std::vector<std::reference_wrapper<Device>> devices_;
};