// Device.hpp
#pragma once

#include <memory>
#include <random>
#include <string>

#include "Request.hpp"
#include "RequestHandler.hpp"
#include "EventScheduler.hpp"
#include "Event.hpp"
#include "Logger/LogSystem.hpp"

class Device {
public:
    Device(int id, double mu, EventScheduler& scheduler, RequestHandler& handler, Logger& logger)
        : id_(id),
        mu_(mu),
        scheduler_(scheduler),
        handler_(handler),
        logger_(logger),
        rng_(std::random_device{}()),
        serviceDist_(mu),
        isBusy_(false),
        serviceStartTime_(0.0),
        busyTime_(0.0) {
    }

    int getId() const noexcept { return id_; }
    bool isFree() const noexcept { return !isBusy_; }
    double getBusyTime() const noexcept { return busyTime_; }

    double start(std::unique_ptr<Request> req, double now) {
        currentRequest_ = std::move(req);
        serviceStartTime_ = now;

        double duration = generateServiceTime();
        double finishTime = now + duration;


        // ПОТОМ вызываем onServed() (который логирует анализ)
        handler_.onServed(*currentRequest_, finishTime);

        // Планируем SERVICE_END
        auto event = std::make_unique<ServiceEndEvent>(finishTime, id_);
        scheduler_.schedule(std::move(event));

        isBusy_ = true;

        return finishTime;
    }

    // 2. ФИНИШ: Просто освобождаем ресурс (вызывается из ServiceEndEvent::handle())
    void finish(double now) {
        busyTime_ += (now - serviceStartTime_);

        if (currentRequest_) {
            double serviceDuration = now - serviceStartTime_;
            double stayTime = now - currentRequest_->getGenerationTime();

            Statistics::getInstance().recordService(currentRequest_->getSourceId(), stayTime, serviceDuration);
            Statistics::getInstance().recordDeviceWork(id_, serviceDuration);
        }

        isBusy_ = false;
        currentRequest_.reset(); // Очищаем указатель на заявку

    }

    double getMu() const noexcept { return mu_; }

    int getCurrentRequestId() const noexcept {
        return currentRequest_ ? currentRequest_->getId() : -1;
    }

    void reset() {
        busyTime_ = 0.0;
        isBusy_ = false;
        currentRequest_.reset();
        serviceStartTime_ = 0.0;
    }

private:
    double generateServiceTime() {
        return serviceDist_(rng_);
    }

    int id_;
    double mu_; 

    EventScheduler& scheduler_;
    RequestHandler& handler_; // Ссылка на AntiCheatHandler
    Logger& logger_;

    std::unique_ptr<Request> currentRequest_;

    std::mt19937 rng_;
    std::exponential_distribution<double> serviceDist_;

    bool isBusy_;
    double serviceStartTime_;
    double busyTime_;
};