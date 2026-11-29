// DispatcherPlacement.hpp
#pragma once

#include <memory>
#include <vector>
#include <string>
#include <functional>
#include <algorithm>

#include "Request.hpp"
#include "Device.hpp"
#include "RingBuffer.hpp"
#include "EventScheduler.hpp"
#include "Logger/LogSystem.hpp"

class DispatcherPlacement {
public:
    DispatcherPlacement(EventScheduler& scheduler, Logger& logger,
        RingBuffer& buffer, std::vector<std::reference_wrapper<Device>>& devices)
        : scheduler_(scheduler),
        logger_(logger),
        buffer_(buffer),
        devices_(devices)
    {
        // === УМНАЯ ОПТИМИЗАЦИЯ ===
        // Сортируем приборы по убыванию mu (производительности).
        // Теперь самый быстрый прибор всегда будет первым в списке.
        std::sort(devices_.begin(), devices_.end(),
            [](const std::reference_wrapper<Device>& a, const std::reference_wrapper<Device>& b) {
                return a.get().getMu() > b.get().getMu();
            });
    }

    void handleNewRequest(std::unique_ptr<Request> req, double currentTime) {

        
        // Ищем ПЕРВЫЙ свободный прибор. 
        // Благодаря сортировке, он автоматически будет самым быстрым (Д2П1 с приоритетом).
        for (auto& deviceRef : devices_) {
            Device& device = deviceRef.get();
            if (device.isFree()) {
                int reqId = req->getId();
                device.start(std::move(req), currentTime);

                logger_.log(LogType::EVENT,
                    Log(currentTime, "Request ID=" + std::to_string(reqId) +
                        " assigned to Device " + std::to_string(device.getId())));
                logger_.log(LogType::STATE,
                    Log(currentTime, getDevicesSnapshot() ));
                return;
            }
        }

        // Если цикл завершился, значит все приборы заняты.
        int reqId = req->getId();

        auto rejectedReq = buffer_.write(std::move(req));

        if (rejectedReq) {
            Statistics::getInstance().recordRejection(rejectedReq->getSourceId());
            logger_.log(LogType::REJECTION,
                Log(currentTime, "Buffer full (D10O3). Rejected oldest Request ID=" +
                    std::to_string(rejectedReq->getId()) +
                    " (age: " + std::to_string(rejectedReq->getAge(currentTime)) + " sec)"));
            logger_.log(LogType::STATE,
                Log(currentTime, buffer_.getSnapshot()));
        }
        else {
            logger_.log(LogType::BUFFER_WRITE,
                Log(currentTime, "Request ID=" + std::to_string(reqId) +
                    " added to buffer"));
            logger_.log(LogType::STATE,
                Log(currentTime, buffer_.getSnapshot()));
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