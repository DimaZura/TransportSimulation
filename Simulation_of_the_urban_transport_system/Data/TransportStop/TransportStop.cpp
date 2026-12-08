//
// Created by mac on 07.11.2026.
//

#include "TransportStop.h"



bool TransportStop::addPassenger(const std::shared_ptr<BaseAgent>& agent, TransportType type) {
    // if (passengerQueue[uint32_t(type)].size() < capacity[uint32_t(type)]) {
        passengerQueue[uint32_t(type)].push_back(agent); // Встает в конец очереди
        return true;
    // }
    // return false; // Остановка переполнена
}


uint32_t TransportStop::getPassengersCount() {
    uint32_t count = 0;
    for (auto& passengers : passengerQueue) {
        for (auto& passenger : passengers) {
            count++;
        }
    }

    return count;
}

uint32_t TransportStop::getPassengersCount(TransportType type) {
    return passengerQueue[uint32_t(type)].size();
}
