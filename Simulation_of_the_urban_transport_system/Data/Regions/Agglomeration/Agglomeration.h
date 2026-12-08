//
// Created by mac on 18.09.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_AGGLOMERATION_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_AGGLOMERATION_H
#include <vector>

#include "Data/Regions/Region/Region.h"

const uint8_t PUPULATION_TYPES = 3;

enum class PopulationType: uint8_t {
    Worker,
    Study,
    Other
};

/// Агломерация
/// 1. матрица регионов
/// 2. число регионов
///     Глобальные параметры конфигурации
/// 3. процент населения по группам
/// 4. размер региона в Км
struct Agglomeration {
    Agglomeration() = default;
    Agglomeration(std::ifstream& input);

    void read(std::ifstream& input, bool log = false);
    void show();

    std::vector<std::vector<Region>> getRegions() const {return regions;}
    /// Возвращает стандартный размер региона
    float getRegionSize() const {return regionSize;}
    /// Возвращает число регионов
    uint32_t getRegionsCount() const {return regionsCount;}
    /// Возвращает число столбцов
    uint32_t getRegionsCols() const;
    /// Возвращает число строк
    uint32_t getRegionsRows() const;
    /// Возвращает регион по индексу
    Region getRegionWithId(uint32_t regionId) const;
    /// Возвращает индекс региона по координатам
    int32_t getRegionId(uint32_t x, uint32_t y) const;
    /// Возвращает положение региона по индексу
    std::pair<uint32_t, uint32_t> getRegionPosition(uint32_t regionId) const;
    /// Возвращает индексы соседних регионов
    std::vector<uint32_t> getNeighborsId(uint32_t regionId) const;
    /// Возвращает дистанцию между регионами
    double getDistance(uint32_t nodeFrom, uint32_t nodeTo) const;

private:
    std::vector<std::vector<Region>> regions;
    uint32_t regionsCount = 0;

    std::array<float, PUPULATION_TYPES> percentage;
    float regionSize = 1;
};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_AGGLOMERATION_H
