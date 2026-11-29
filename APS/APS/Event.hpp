// Event.hpp
#pragma once

#include <memory>

enum class EventType {
    SERVICE_END = 0,
    ARRIVAL = 1
};

class SimulationEngine; // forward declaration
class Request;          // forward declaration

class Event {
public:
    virtual ~Event() = default;

    virtual void handle(SimulationEngine& engine) = 0;
    virtual EventType getType() const = 0;

    double getTime() const { return time_; }

protected:
    explicit Event(double time) : time_(time) {}

private:
    double time_;
};

class ArrivalEvent : public Event {
public:
    // ƒќЅј¬»Ћ sourceId: без него Engine не узнает, у какого Source просить следующую за€вку!
    ArrivalEvent(double time, int sourceId, std::unique_ptr<Request> req)
        : Event(time), sourceId_(sourceId), request_(std::move(req)) {
    }

    // ќбъ€вление есть, реализаци€ будет в .cpp файле, чтобы избежать циклического include
    void handle(SimulationEngine& engine) override;

    EventType getType() const override { return EventType::ARRIVAL; }

    int getSourceId() const { return sourceId_; }
    std::unique_ptr<Request> getRequest() { return std::move(request_); }

private:
    int sourceId_;
    std::unique_ptr<Request> request_;
};

class ServiceEndEvent : public Event {
public:
    ServiceEndEvent(double time, int deviceId)
        : Event(time), deviceId_(deviceId) {
    }

    // ќбъ€вление есть, реализаци€ будет в .cpp файле
    void handle(SimulationEngine& engine) override;

    EventType getType() const override { return EventType::SERVICE_END; }

    int getDeviceId() const { return deviceId_; }

private:
    int deviceId_;
};