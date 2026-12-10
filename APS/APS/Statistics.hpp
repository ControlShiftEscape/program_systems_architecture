// Statistics.hpp
#pragma once

#include <iostream>
#include <map>
#include <vector>
#include <iomanip>
#include <string>

class Statistics {
public:
    static Statistics& getInstance() {
        static Statistics instance;
        return instance;
    }

    Statistics(const Statistics&) = delete;
    Statistics& operator=(const Statistics&) = delete;

    void recordArrival(int sourceId) {
        sourceData_[sourceId].totalRequests++;
    }

    void recordRejection(int sourceId) {
        sourceData_[sourceId].rejectedRequests++;
    }

    void recordService(int sourceId, double stayTime, double serviceTime) {
        auto& data = sourceData_[sourceId];
        data.servedRequests++;

        data.sumStay += stayTime;
        data.sumStay2 += stayTime * stayTime;

        data.sumServ += serviceTime;
        data.sumServ2 += serviceTime * serviceTime;

        double buffTime = stayTime - serviceTime;
        data.sumBuff += buffTime;
        data.sumBuff2 += buffTime * buffTime;
    }

    void recordDeviceWork(int deviceId, double duration) {
        deviceWorkTime_[deviceId] += duration;
    }

    void printTables(double totalSimTime) {
        printSourceTable();
        printDeviceTable(totalSimTime);
    }

    void reset() {
        sourceData_.clear();
        deviceWorkTime_.clear();
    }

    double getRejectionProbability() const {
        int total = 0;
        int rejected = 0;
        for (const auto& pair : sourceData_) {
            total += pair.second.totalRequests;
            rejected += pair.second.rejectedRequests;
        }
        return total > 0 ? (double)rejected / total : 0.0;
    }

    int getTotalRequests() const {
        int total = 0;
        for (const auto& pair : sourceData_) {
            total += pair.second.totalRequests;
        }
        return total;
    }

    int getTotalRejected() const {
        int rejected = 0;
        for (const auto& pair : sourceData_) {
            rejected += pair.second.rejectedRequests;
        }
        return rejected;
    }

    double getTotalStayTime() const {
        double totalStay = 0.0;
        for (const auto& pair : sourceData_) {
            totalStay += pair.second.sumStay;
        }
        return totalStay;
    }

    double getAverageStayTime() const {
        int total = getTotalRequests();
        return total > 0 ? getTotalStayTime() / total : 0.0;
    }

    double getAverageDeviceUtilization(double totalSimTime) const {
        if (deviceWorkTime_.empty() || totalSimTime <= 0.0) return 0.0;

        double totalWork = 0.0;
        for (const auto& pair : deviceWorkTime_) {
            totalWork += pair.second;
        }

        return totalWork / (deviceWorkTime_.size() * totalSimTime);
    }

    double calculateCost(
        int numDevices,
        int bufferSize,
        double deviceCost,
        double bufferSlotCost,
        double timePenalty
    ) const {
        double infrastructure = numDevices * deviceCost + bufferSize * bufferSlotCost;
        double avgStayTime = getAverageStayTime();
        double timeCost = avgStayTime * getTotalRequests() * timePenalty;

        return infrastructure + timeCost;
    }

    // Выводит сводную таблицу со средними показателями для отчёта
    void printSummary(int numDevices, int bufferSize, double lambda,
        double deviceCost, double bufferSlotCost, double timePenalty) const {
        double p_rej = getRejectionProbability();
        double t_stay = getAverageStayTime();
        double k_isp = getAverageDeviceUtilization(10000.0); // передай реальное время симуляции
        double totalCost = calculateCost(numDevices, bufferSize, deviceCost, bufferSlotCost, timePenalty);

        std::cout << "\n=== Summary for Report ===\n";
        std::cout << std::fixed << std::setprecision(3);
        std::cout << "Clients: " << sourceData_.size() << "\n";
        std::cout << "Specialists: " << numDevices << "\n";
        std::cout << "Buffer: " << bufferSize << "\n";
        std::cout << "Lambda: " << lambda << "\n";
        std::cout << "Utilization (K_исп): " << k_isp << "\n";
        std::cout << "P_rej: " << p_rej << "\n";
        std::cout << "T_stay: " << t_stay << "\n";
        std::cout << "Total cost: " << totalCost << " у.е.\n";
        std::cout << "=========================\n";
    }

private:
    Statistics() = default;

    struct SourceStats {
        int totalRequests = 0;
        int rejectedRequests = 0;
        int servedRequests = 0;

        double sumStay = 0, sumStay2 = 0;
        double sumServ = 0, sumServ2 = 0;
        double sumBuff = 0, sumBuff2 = 0;
    };

    std::map<int, SourceStats> sourceData_;
    std::map<int, double> deviceWorkTime_;

    double calcVariance(double sum, double sum2, int count) {
        if (count == 0) return 0.0;
        double avg = sum / count;
        double avg2 = sum2 / count;
        double variance = avg2 - (avg * avg);
        return variance > 0 ? variance : 0.0;
    }

    void printSourceTable() {
        std::cout << "\n=== Table 1: Source characteristics ===\n";
        std::cout << std::left
            << std::setw(8) << "Source"
            << std::setw(10) << "Requests"
            << std::setw(10) << "p_rej"
            << std::setw(10) << "T_stay"
            << std::setw(10) << "TBuff"
            << std::setw(10) << "Tserv"
            << std::setw(10) << "DBuff"
            << std::setw(10) << "Dserv" << "\n";

        for (const auto& pair : sourceData_) {
            int id = pair.first;
            const auto& s = pair.second;

            int count = s.servedRequests > 0 ? s.servedRequests : 1;

            double tStay = s.sumStay / count;
            double tServ = s.sumServ / count;
            double tBuff = s.sumBuff / count;

            double pRej = s.totalRequests > 0 ? (double)s.rejectedRequests / s.totalRequests : 0.0;

            double dBuff = calcVariance(s.sumBuff, s.sumBuff2, count);
            double dServ = calcVariance(s.sumServ, s.sumServ2, count);

            std::cout << std::left
                << std::setw(8) << id
                << std::setw(10) << s.totalRequests
                << std::fixed << std::setprecision(2)
                << std::setw(10) << pRej
                << std::setw(10) << tStay
                << std::setw(10) << tBuff
                << std::setw(10) << tServ
                << std::setprecision(6) << std::setw(10) << dBuff
                << std::setw(10) << std::setprecision(6) << dServ << "\n" << std::setprecision(2);
        }
    }

    void printDeviceTable(double totalSimTime) {
        std::cout << "\n=== Table 2: Statistics by devices ===\n";
        std::cout << std::left
            << std::setw(10) << "Device"
            << std::setw(15) << "Coefficient"
            << std::setw(15) << "Working time" << "\n";

        double totalOccupied = 0.0;

        for (const auto& pair : deviceWorkTime_) {
            int id = pair.first;
            double workTime = pair.second;
            totalOccupied += workTime;

            double coeff = totalSimTime > 0 ? workTime / totalSimTime : 0.0;

            std::cout << std::left
                << std::setw(10) << ("D" + std::to_string(id))
                << std::fixed << std::setprecision(2)
                << std::setw(15) << coeff
                << std::setw(15) << workTime << "\n";
        }

        std::cout << "\nTotal time occupied: " << std::fixed << std::setprecision(2) << totalOccupied << "\n";
    }
};