//
// Created by mac on 25.09.2026.
//

#include "TransportLine.h"


void TransportLine::setType(uint8_t inType) {
    // TRANSPORT_TYPES у вас равен 5 (индексы от 0 до 4)
    if (inType >= TRANSPORT_TYPES) {
        std::cerr << "[Критическая ошибка] Попытка установить невалидный тип транспорта: "
                  << static_cast<int>(inType) << ". Сброс на Walk (4).\n";
        type = TransportType::Walk; // или вызывайте assert(false);
        return;
    }
    type = static_cast<TransportType>(inType);
}

void TransportLine::show() {
    std::cout << "id = " << id << std::endl;
    std::cout << "type = " << int(type) << std::endl;
    std::cout << "route: ";
    for (uint32_t node : route) {
        std::cout << node << " ";
    }
    std::cout << std::endl;
}
