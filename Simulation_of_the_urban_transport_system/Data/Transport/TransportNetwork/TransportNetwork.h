//
// Created by mac on 18.09.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTNETWORK_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTNETWORK_H
#include <vector>

#include "Data/Agent/TransportPath/TransportPath.h"
#include "Data/Transport/TransportEdge/TransportEdge.h"
#include "Data/Transport/TransportNode/TransportNode.h"
#include "Data/Transport/TransportLine/TransportLine.h"


///  Транспортная сеть
/// 1. узлы транспортной сети
/// 2. линии транспортной сети
class TransportNetwork {
public:
    TransportNetwork() = default;
    TransportNetwork(std::ifstream& input);

    /// Считывание файла
    void read(std::ifstream& input, bool log = false);


    void show();

    const std::vector<TransportNode>& getNodes() const { return nodes; }
    const std::vector<TransportLine>& getLines() const { return lines; }


private:
    // Узлы сети
    // исходные данные берутся из файла конфигурации
    std::vector<TransportNode> nodes;

    // Линии транспортной сети
    // определяются исходя из конфигурации узлов и участков
    std::vector<TransportLine> lines;
};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTNETWORK_H
