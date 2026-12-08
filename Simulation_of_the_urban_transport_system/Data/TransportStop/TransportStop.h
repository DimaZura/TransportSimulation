//
// Created by mac on 07.11.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTSTOP_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTSTOP_H
#include <queue>

#include "Data/Agent/Agent.h"


class TransportStop {
public:
    TransportStop() = default;
    TransportStop(uint32_t inRegionId, std::array<uint32_t, TRANSPORT_TYPES> inCapacity)
        : regionId(inRegionId), capacity(inCapacity) {}

    // Добавление агента в конец очереди
    bool addPassenger(const std::shared_ptr<BaseAgent>& agent, TransportType type);

    // Возвращает ссылку на очередь для гибкой работы (например, для автобуса)
    std::deque<std::shared_ptr<BaseAgent>>& getQueue(TransportType type) {
        return passengerQueue[uint32_t(type)];
    }

    [[nodiscard]] uint32_t getRegionId() const { return regionId; }
    uint32_t getPassengersCount();
    uint32_t getPassengersCount(TransportType type);
private:
    uint32_t regionId = 0;

    std::array<uint32_t, TRANSPORT_TYPES> capacity;
    std::array<std::deque<std::shared_ptr<BaseAgent>>, TRANSPORT_TYPES> passengerQueue;
};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTSTOP_H
