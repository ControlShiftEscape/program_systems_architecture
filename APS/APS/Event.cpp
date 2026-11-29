// Event.cpp
#include "Event.hpp"
#include "SimulationEngine.hpp" // Здесь это безопасно и необходимо

void ArrivalEvent::handle(SimulationEngine& engine) {
    // Передаем управление движку: "Обработай прибытие от этого источника с этой заявкой"
    engine.processArrival(sourceId_, std::move(request_));
}

void ServiceEndEvent::handle(SimulationEngine& engine) {
    // Передаем управление движку: "Прибор с таким-то ID освободился"
    engine.processServiceEnd(deviceId_);
}