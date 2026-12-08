//
// Created by mac on 18.09.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_REGION_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_REGION_H
#include <vector>

#include "global.h"



struct Region {
public:

    Region() = default;
    Region(uint32_t inId, std::array<uint32_t, REGION_TYPES> inVolumes);

    void show();

    uint32_t getId() const {return this->id;};
    // TODO: Проверить как будет работать перевод в uint8_t
    uint32_t getResidentsCount() const {return volumes[uint32_t(RegionType::Residential)];}

    uint32_t getWorkSize() const {return volumes[uint32_t(RegionType::Working)];}

private:
    uint32_t id;

    // Массив указывает на то какой объем людей соответствует типам этого района
    std::array<uint32_t, REGION_TYPES> volumes;

};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_REGION_H
