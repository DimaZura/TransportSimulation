//
// Created by mac on 16.10.2026.
//

#include "TransportScheduleGenerator.h"


void TransportScheduleGenerator::start(std::vector<std::shared_ptr<Transport>>& transports) {
    std::cout << "TransportScheduleGenerator::start is started" << std::endl;

    // Безопасная хэш-таблица: сопоставляет lineId со списком указателей на объекты транспорта
    std::unordered_map<uint32_t, std::vector<std::shared_ptr<Transport>>> lineIdToTransports;

    // 1. Группируем транспорт по линиям
    for (const auto& transport : transports) {
        if (!transport) continue; // Защита от nullptr указателей в векторе

        uint32_t lineId = transport->getLineId();

        // C++20/C++23 метод: если ключа нет, создается пустой вектор, и мы сразу пушим туда указатель
        lineIdToTransports[lineId].push_back(transport);
    }

    // 2. Распределяем расписание выезда из депо для каждой линии
    for (auto& [lineId, transportList] : lineIdToTransports) {
        uint32_t startTime = 60 * 6; // Начало смены (06:00)
        uint32_t step = 3;          // Интервал движения между автобусами (15 минут)
        uint32_t workTime = 60 * 24; // Окончание смены

        for (auto& transport : transportList) {
            // Прямой и абсолютно безопасный доступ к полям объекта без использования индексов вектора
            transport->setExitFromDepo(startTime);
            transport->setWaitFor(startTime);
            transport->setEntranceToDepo(workTime);

            // Следующий автобус выедет на маршрут позже на величину интервала (step)
            startTime += step;
        }
    }
}

