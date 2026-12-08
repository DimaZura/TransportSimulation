//
// Created by mac on 07.11.2026.
//

#include "AgglomerationContext.h"



uint32_t AgglomerationContext::timeToTravelStraightLine(uint32_t nodeFrom, uint32_t nodeTo, TransportType transportType) {
    // дистанция
    double distance = this->agg.getDistance(nodeFrom, nodeTo);
    // скорость перемещения
    uint32_t speed = TransportConfig::transportSpeed[uint8_t(transportType)];

    double timeTravel = distance / static_cast<double>(speed)*60;

    // TODO перевести модель на секунды
    // В модели минимальная единица времени это 1 минута
    return timeTravel>1 ? static_cast<uint32_t>(timeTravel) : 1;
}