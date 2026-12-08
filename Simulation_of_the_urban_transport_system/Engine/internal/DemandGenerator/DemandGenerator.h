//
// Created by mac on 26.09.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_DEMANDGENERATOR_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_DEMANDGENERATOR_H

#include "Data/Agent/Agent.h"
#include "Data/Regions/Agglomeration/Agglomeration.h"
#include "Data/Transport/TransportNetwork/TransportNetwork.h"
#include "Engine/internal/PathFinder/PathFinder.h"
#include <random>

/// Генератор спроса
/// Позволяет сопоставить множеству агентов их места работы, при условии, что их достаточно
/// Поля класса - временные переменные инициализирующиеся в конструкторе
class DemandGenerator {
public:
    DemandGenerator(const Agglomeration *inAgg, const TransportNetwork *inNetwork);
    ~DemandGenerator();

    void start(std::vector<std::shared_ptr<Human>>& people);

private:
    const Agglomeration* agg;
    const TransportNetwork* network;
    PathFinder* pathFinder;

    int32_t findWorkRegion(uint32_t homeRegion);
    uint32_t regionsCount;
    uint32_t freeRegionsCount;
    std::vector<std::pair<uint32_t, bool>> workRegionsCurrSize;

    std::mt19937 rng{std::random_device{}()};
    double workSigma = 4.0;
};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_DEMANDGENERATOR_H
