//
// Created by mac on 07.10.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTINITIALIZER_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTINITIALIZER_H
#include "Data/Agent/Agent.h"
#include "Data/Transport/TransportNetwork/TransportNetwork.h"

/// Создатель транспорта
/// На основе линий транспортной сети создает подходящих для них агентов транспорта
class TransportInitializer {
public:
    TransportInitializer(TransportNetwork* inNetwork) : network(inNetwork) {};

    void initializeTransport(std::vector<std::shared_ptr<Transport>>& transports);

private:
    TransportNetwork* network;
};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTINITIALIZER_H
