//
// Created by mac on 10.11.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_RESULTLOG_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_RESULTLOG_H
#include "Data/Logs/FraimLog/FraimLog.h"


struct WorkloadPoint;

struct ResultLog {
    // Загрузка остановок
    // Ключ хэш таблицы — region_id
    // Содержимое - вектор загруженности
    std::unordered_map<uint32_t, std::vector<WorkloadPoint>> stopsWorkload;


    /// иные метаданные

    // Срез путей перемещения агентов со временем

    // Средние данные моделирование
    // процент людей которые добирались до работы на 30% / 50% / 100% больше нормы
    // графики заполненности транспорта PassengerCount(time)



    void show();

    bool save(const std::string& directoryPath);
};

#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_RESULTLOG_H
