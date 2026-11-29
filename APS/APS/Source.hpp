// Source.hpp
#pragma once

#include <memory>
#include <random>

#include "Request.hpp"
#include "Emulator.hpp"
#include "EmulatorContext.hpp"
#include "Statistics.hpp"

class Source {
public:
    Source(int id, double lambda, Emulator& emulator, EmulatorContext& context, int& requestIdCounter)
        : id_(id),
        lambda_(lambda),
        emulator_(emulator),
        context_(context),
        rng_(std::random_device{}()),
        dist_(lambda),
        requestIdCounter_(requestIdCounter) {
    }

    // Генерирует интервал до следующей заявки по закону ИЗ1
    double generateNextInterval() {
        return dist_(rng_);
    }

    // Генерирует заявку с уникальным ID из общего счётчика
    std::unique_ptr<Request> generateRequest(double currentTime) {
        Statistics::getInstance().recordArrival(id_);
        int reqId = requestIdCounter_++;  // инкремент глобального счётчика
        auto payload = emulator_.emulate(context_);
        return std::make_unique<Request>(reqId, id_, currentTime, std::move(payload));
    }

    int getId() const noexcept { return id_; }
    double getLambda() const noexcept { return lambda_; }

private:
    int id_;
    double lambda_;

    Emulator& emulator_;
    EmulatorContext& context_;

    std::mt19937 rng_;
    std::exponential_distribution<double> dist_;

    int& requestIdCounter_;  // ссылка на внешний счётчик
};