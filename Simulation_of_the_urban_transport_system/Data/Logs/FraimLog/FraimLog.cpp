//
// Created by mac on 10.11.2026.
//

#include "FraimLog.h"

void FraimLog::show() {
    std::cout << "time: " + std::to_string(time) << std::endl;
    for (auto [stopId, count] : stopsWorkload) {
        std::cout << stopId << ": " << count << '\n';
    }
    std::cout << '\n';
}