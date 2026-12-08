//
// Created by mac on 14.11.2026.
//

#include "ModelData.h"


/**
 * @def Совершает добавление состояние нагрузки остановки
 * @param workloadPoint
 * @param region_id
 * @return true - если остановка уже есть в списке
 *         false - если остановки не было в таблице
 */
bool ModelData::addStopWorkload(WorkloadPoint workloadPoint, uint32_t region_id) {

    auto stopWorkloadsIt = stopsWorkload.find(region_id);
    if (stopWorkloadsIt == stopsWorkload.end()) {
        std::vector workloadPoints {workloadPoint};
        stopsWorkload.insert(std::make_pair(region_id, workloadPoints));
        return false;
    }

    auto& stopWorkloads = stopWorkloadsIt->second;
    stopWorkloads.push_back(workloadPoint);

    return true;
}

/**
 * @def Совершает добавление состояния нагрузки рейса
 * @param workloadPoint
 * @param transport_id
* @return true - если этот рейс уже есть в списке
 *         false - если этого рейса не было в таблице
 */
bool ModelData::addVehicleTimelineWorkload(WorkloadPoint workloadPoint, uint32_t transport_id) {

    auto transportWorkloadsIt = VehicleTimeline.find(transport_id);
    if (transportWorkloadsIt == VehicleTimeline.end()) {
        std::vector workloadPoints {workloadPoint};
        VehicleTimeline.insert(std::make_pair(transport_id, workloadPoints));
        return false;
    }


     return true;
}
