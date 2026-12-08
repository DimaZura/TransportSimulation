//
// Created by mac on 18.09.2026.
//

#include "TransportNode.h"

#include <iostream>
#include <fstream>


TransportNode::TransportNode(
    uint32_t inId,
    uint32_t inX,
    uint32_t inY,
    std::array<uint32_t, TRANSPORT_TYPES> inCapacity) {

    id = inId;
    x = inX;
    y = inY;
    capacity = inCapacity;
}

void TransportNode::show() {
    std::cout << "id = " << id <<"\nx = " << x << "\ny = " << y << std::endl;
    std::cout << "capacity: ";
    for (uint32_t c : capacity) {
        std::cout << c << " ";
    }
    std::cout << std::endl;
}
