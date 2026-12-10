// main.cpp
#include <iostream>
#include <vector>
#include <functional>
#include <cmath>

#include "Config.hpp"
#include "SimulationEngine.hpp"
#include "Statistics.hpp"
#include "Source.hpp"
#include "Device.hpp"
#include "RingBuffer.hpp"
#include "DispatcherPlacement.hpp"
#include "DispatcherSelection.hpp"
#include "EventScheduler.hpp"
#include "anticheat/AntiCheatHandler.hpp"
#include "anticheat/TelemetryAnalyzer.hpp"
#include "anticheat/PlayerProfileStore.hpp"
#include "anticheat/TelemetryEmulator.hpp"
#include "anticheat/ACContext.hpp"
#include "Logger/LogSystem.hpp"

int probeN(SimulationEngine& engine, Logger& logger) {
    const double T_ALPHA = 1.643;
    const double DELTA = 0.1;

    double N = 100.0;
    double p_prev = 0.0;
    const int MAX_ITERATIONS = 10;

    logger.turnAutoLog(false);
    std::cout << "=== Starting N probing (пристрелка) ===\n";

    for (int iter = 0; iter < MAX_ITERATIONS; ++iter) {
        Statistics::getInstance().reset();
        engine.setMaxRequests(static_cast<int>(N));

        engine.run();

        double p_curr = Statistics::getInstance().getRejectionProbability();

        std::cout << "Iter " << iter << ": N=" << static_cast<int>(N)
            << ", p_rej=" << p_curr << "\n";

        if (iter > 0 && std::abs(p_prev - p_curr) < 0.1 * p_prev) {
            std::cout << "Convergence achieved!\n";
            break;
        }

        if (p_curr > 1e-9) {
            N = (T_ALPHA * T_ALPHA * (1.0 - p_curr)) / (p_curr * DELTA * DELTA);
        }
        else {
            N *= 10.0;
            std::cout << "p is 0. Increasing N x10.\n";
        }

        p_prev = p_curr;
    }

    logger.turnAutoLog(true);
    std::cout << "=== Probing finished. Final N = " << static_cast<int>(N) << " ===\n\n";

    return static_cast<int>(N);
}

int main() {
    setlocale(LC_ALL, "");
    try {
        Config& config = Config::getInstance();

        config.loadFromFile("config.txt");

        Logger logger;
        EventScheduler scheduler(logger);
        RingBuffer buffer(config.getBufferSize());

        TelemetryEmulator emulator;
        TelemetryAnalyzer analyzer;
        PlayerProfileStore store;
        AntiCheatHandler handler(analyzer, store, logger);

        int globalRequestIdCounter = 1;

        std::vector<Source> sources;
        std::vector<ACContext> contexts;
        std::vector<Device> devices;

        config.populateSimulation(sources, contexts, devices, emulator, scheduler, handler, logger, globalRequestIdCounter);

        std::vector<std::reference_wrapper<Source>> sourceRefs(sources.begin(), sources.end());
        std::vector<std::reference_wrapper<Device>> deviceRefs(devices.begin(), devices.end());

        DispatcherPlacement dp(scheduler, logger, buffer, deviceRefs);
        DispatcherSelection dv(scheduler, logger, buffer, deviceRefs);

        SimulationEngine engine(scheduler, logger, dp, dv, sourceRefs, deviceRefs, config.getMaxSimTime(), globalRequestIdCounter);

        //int finalN = probeN(engine, logger);
        int finalN = 3000;

        logger.turnAutoLog(true);

        Statistics::getInstance().reset();
        engine.setMaxRequests(finalN);

        std::cout << "Starting final simulation (N=" << finalN << ")...\n";
        engine.run();
        std::cout << "Simulation completed.\n";

        // === Ёкономический анализ ===
        int numDevices = config.getNumDevices();
        int bufferSize = config.getBufferSize();

        double p_rej = Statistics::getInstance().getRejectionProbability();
        double t_stay = Statistics::getInstance().getAverageStayTime();

        // ƒл€ K_исп нужно врем€ симул€ции - берЄм из Engine (добавь геттер если нет)
        // double k_isp = Statistics::getInstance().getAverageDeviceUtilization(engine.getTotalSimTime());
        // ѕока используем приближение или добавь метод getTotalSimTime() в Engine

        double totalCost = Statistics::getInstance().calculateCost(
            numDevices,
            bufferSize,
            config.getDeviceCost(),
            config.getBufferSlotCost(),
            config.getTimePenalty()
        );



        std::cout << "\n=== Economic Analysis ===\n";
        std::cout << "Devices: " << numDevices << "\n";
        std::cout << "Buffer size: " << bufferSize << "\n";
        std::cout << "p_rej: " << p_rej << "\n";
        std::cout << "T_stay: " << t_stay << "\n";
        // std::cout << "K_исп: " << k_isp << "\n";
        std::cout << "Total cost: " << totalCost << " у.е.\n";


        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}