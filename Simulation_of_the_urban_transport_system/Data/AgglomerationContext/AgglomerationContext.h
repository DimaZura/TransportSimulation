//
// Created by mac on 07.11.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_CONTEXT_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_CONTEXT_H
#include <utility>

#include "Data/MinHeap/MinHeap.h"
#include "Data/Regions/Agglomeration/Agglomeration.h"
#include "Data/Transport/TransportNetwork/TransportNetwork.h"
#include "Data/TransportStop/TransportStop.h"


struct AgglomerationContext {
public:
    AgglomerationContext(
        Agglomeration& inAgg,
        TransportNetwork& inNetwork,
        MinHeap& inMinHeap,
        std::unordered_map<uint32_t, TransportStop>& inTransportStops)
    : agg(inAgg), network(inNetwork), minHeap(inMinHeap), transportStops(std::move(inTransportStops)) {}

    Agglomeration& agg;
    TransportNetwork& network;
    MinHeap& minHeap;
    // Ключ - region_id
    std::unordered_map<uint32_t, TransportStop> transportStops;

    uint32_t time = 0;

    // Время поездки по прямой
    uint32_t timeToTravelStraightLine(uint32_t nodeFrom, uint32_t nodeTo, TransportType transportType);
};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_CONTEXT_H
