//
// Created by mac on 16.10.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTSCHEDULEGENERATOR_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTSCHEDULEGENERATOR_H
#include <vector>

#include "Data/Agent/Agent.h"


class TransportScheduleGenerator {
public:
    TransportScheduleGenerator() = default;

    void start(std::vector<std::shared_ptr<Transport>>& transports);

};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTSCHEDULEGENERATOR_H
