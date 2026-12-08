//
// Created by mac on 16.10.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_POPULATIONSCHEDULEGENERATOR_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_POPULATIONSCHEDULEGENERATOR_H
#include "Data/Agent/Agent.h"
#include "Data/Transport/TransportNetwork/TransportNetwork.h"
#include "Engine/internal/PathTimeCalculator/PathTimeCalculator.h"


class PopulationScheduleGenerator {
public:
    PopulationScheduleGenerator(const Agglomeration& inAgg, const TransportNetwork& inNetwork)  : agg(inAgg),
    network(inNetwork), timeCalculator(inAgg, inNetwork) {}


    void start(std::vector<std::shared_ptr<Human>>& people);

private:

    const Agglomeration& agg;
    const TransportNetwork& network;
    PathTimeCalculator timeCalculator;

};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_POPULATIONSCHEDULEGENERATOR_H
