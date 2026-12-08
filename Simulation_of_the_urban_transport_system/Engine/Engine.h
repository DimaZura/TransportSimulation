//
// // Created by mac on 18.09.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_ENGINE_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_ENGINE_H

#include "Data/Agent/Agent.h"
#include "Data/Logs/ResultLog/ResultLog.h"
#include "Data/Regions/Agglomeration/Agglomeration.h"
#include "Data/Transport/TransportNetwork/TransportNetwork.h"
#include "internal/Model/Model.h"


class Engine {
public:
    struct StartConfig {
        const char* fileNameNetwork;
        const char* fileNameAgglomeration;
    };


    static ResultLog start(StartConfig startConfig);


private:
};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_ENGINE_H
