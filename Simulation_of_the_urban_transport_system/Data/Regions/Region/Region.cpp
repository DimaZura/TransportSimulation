//
// Created by mac on 18.09.2026.
//

#include "Region.h"

#include <iostream>
#include <ostream>


Region::Region(uint32_t inId, std::array<uint32_t, REGION_TYPES> inVolumes) {
    id = inId;
    volumes = inVolumes;
}


void Region::show() {
    std::cout << "№" << id << " ";

    for (int i = 0; i < volumes.size(); i++) {
        std::cout << volumes[i] << " ";
    }
    std::cout << std::endl;
}
