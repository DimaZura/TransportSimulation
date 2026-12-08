//
// Created by mac on 26.09.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_MODEL_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_MODEL_H
#include <vector>

#include "Data/Agent/Agent.h"
#include "Data/MinHeap/MinHeap.h"
#include "Data/Regions/Agglomeration/Agglomeration.h"
#include "Data/Transport/TransportNetwork/TransportNetwork.h"
#include "Data/AgglomerationContext/AgglomerationContext.h"
#include "Data/Logs/ResultLog/ResultLog.h"


/// Модель симуляции
/// Проводит симуляцию на основе полученных данных
class Model {
public:
    Model(
        std::vector<std::shared_ptr<BaseAgent>>& inAgents,
        Agglomeration& agg,
        TransportNetwork& network
        );


    ModelData start();

private:


    MinHeap minHeap;
    TransportNetwork& network;
    Agglomeration& agg;


    void Loop(AgglomerationContext& context, ModelData& mData);

    void addFrameState(ModelData& mData, AgglomerationContext& context);


};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_MODEL_H
