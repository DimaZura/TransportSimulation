//
// Created by mac on 18.09.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTNODE_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTNODE_H
#include <array>
#include <cstdint>

#include "global.h"

///  Узел транспортной сети
///  1. индекс узла
///  2. положение
///  3. пропускная способность (максимальное число людей которое может находится на станции в один момент времени)
struct TransportNode {
    // Индекс узла
    uint32_t id;

    // Координаты узла
    uint32_t x, y;

    // Массив указывает на пропускную способность каждого вида транспорта
    // по данному узлу
    std::array<uint32_t, TRANSPORT_TYPES> capacity;

    TransportNode() = default;
    TransportNode(
        uint32_t inId,
        uint32_t inX,
        uint32_t inY,
        std::array<uint32_t, TRANSPORT_TYPES> inCapacity);

    void show();

    [[nodiscard]] uint32_t getId() const {return id;}
    [[nodiscard]] std::array<uint32_t, TRANSPORT_TYPES> getCapacity() const {return capacity;};
};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTNODE_H
