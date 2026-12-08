//
// Created by mac on 07.10.2026.
//

#include "TransportInitializer.h"


void TransportInitializer::initializeTransport(std::vector<std::shared_ptr<Transport>>& transports) {
    std::cout << "TransportInitializer::initializeTransport is started" << std::endl;

    const auto lines = network->getLines();

    for (const auto& line : lines) {
        const uint32_t nodesCount = line.getNodesCount();

        if (nodesCount <= 1) {
            continue;
        }

        const TransportType type = line.getType();
        const uint32_t lineId = line.getId();

        // Определяем количество транспортных средств на линии.
        // Метро: транспорт на каждой остановке маршрута.
        // Остальные виды: транспорт примерно на каждой второй остановке.
        uint32_t iterationsCount = (nodesCount + 1) / 2;

        if (type == TransportType::Metro) {
            iterationsCount = nodesCount;
        }

        /// так как линия двунаправленная
        iterationsCount = iterationsCount*2;

        // Создаём транспорт. Время отправления будет определяться
        // логикой движения транспорта.
        for (uint32_t i = 0; i < iterationsCount; ++i) {
            std::shared_ptr<Transport> transport = std::make_shared<Transport>(lineId, type);
            transports.push_back(transport);
        }
    }
}
