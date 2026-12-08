//
// Created by mac on 25.09.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTLINE_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTLINE_H
#include <cstdint>
#include <vector>

#include "global.h"

/// Линия транспортной сети
/// 1. индекс линии
/// 2. тип транспорта
/// 3. направленный маршрут
struct TransportLine {

    uint32_t id;
    TransportType type;

    std::vector<uint32_t> route;

    TransportLine() = default;
    TransportLine(
        uint32_t inId,
        TransportType inType,
        std::vector<uint32_t> inRoute)
    : id(inId), type(inType), route(inRoute) {}

    void setId(uint32_t inId) { id = inId; }
    void setType(TransportType inType) { type = inType; }
    void setType(uint8_t inType);
    void setRoute(std::vector<uint32_t> inRoute) { route = inRoute; }

    [[nodiscard]] uint32_t getNodesCount() const {return route.size();}
    [[nodiscard]] TransportType getType() const {return type;}
    [[nodiscard]] uint32_t getId() const {return id;}
    void show();
};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTLINE_H
