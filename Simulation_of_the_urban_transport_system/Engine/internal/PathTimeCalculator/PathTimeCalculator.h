//
// Created by mac on 16.10.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_PATHTIMECALCULATOR_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_PATHTIMECALCULATOR_H
#include "Data/Agent/TransportPath/TransportPath.h"
#include "Data/Regions/Agglomeration/Agglomeration.h"
#include "Data/Transport/TransportNetwork/TransportNetwork.h"


class PathTimeCalculator {
public:

    PathTimeCalculator(const Agglomeration& inAgg, const TransportNetwork& inNetwork) : agg(inAgg), network(inNetwork) {};

    /// Рассчитывание времени пути
    uint32_t calculatePathTime(const TransportPath& path, const TransportNetwork& network) const;

private:
    const Agglomeration& agg;
    const TransportNetwork& network;

};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_PATHTIMECALCULATOR_H
