//
// Created by mac on 26.09.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_POPULATIONINITIALIZER_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_POPULATIONINITIALIZER_H
#include "Data/Agent/Agent.h"
#include "Data/Regions/Agglomeration/Agglomeration.h"


/// Создатель агентов людей.
/// Создает список агентов людей по полученной агломерации
class PopulationInitializer {
public:
    PopulationInitializer(const Agglomeration* inAgg) : agg(inAgg) {};

    void initializePopulation(std::vector<std::shared_ptr<Human>> &people) const;


private:
    const Agglomeration* agg;
};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_POPULATIONINITIALIZER_H
