//
// Created by mac on 14.11.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_MODELTEMPDATA_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_MODELTEMPDATA_H
#include <cstdint>
#include <vector>

#include "Data/Logs/FraimLog/FraimLog.h"

// точка загруженности во времени
struct WorkloadPoint {
    uint32_t time;      // временная отметка
    uint32_t workout;   // загруженности
};


struct ModelData {



    ///
    /// Данные внешней среды
    ///

    // Загрузка остановок
    // Ключ хэш таблицы — region_id
    // Содержимое - вектор загруженности
    std::unordered_map<uint32_t, std::vector<WorkloadPoint>> stopsWorkload;

    bool addStopWorkload(WorkloadPoint workloadPoint, uint32_t region_id);
    ///
    /// Данные иерархии @class BaseAgent
    ///

    ///
    /// Данные для транспорта
    ///

    // Ключ хэш таблицы — transport_id
    // Содержимое - вектор загруженности
    std::unordered_map<uint32_t, std::vector<WorkloadPoint>> VehicleTimeline;    // История каждого транспорта

    bool addVehicleTimelineWorkload(WorkloadPoint workloadPoint, uint32_t transport_id);


    // внешний id - line_id / вложенный содержит поля - transport_d (индексы VehicleTimeline)
    std::vector<std::vector<uint32_t>> Lines;                   // Все рейсы линий линии



};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_MODELTEMPDATA_H
