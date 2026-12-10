// Event.cpp
#include "Event.hpp"
#include "SimulationEngine.hpp"

void ArrivalEvent::handle(SimulationEngine& engine) {
    engine.processArrival(sourceId_, std::move(request_));
}

void ServiceEndEvent::handle(SimulationEngine& engine) {
    engine.processServiceEnd(deviceId_);
}