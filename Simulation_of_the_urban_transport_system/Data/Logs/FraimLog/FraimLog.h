//
// Created by mac on 10.11.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_FRAIMLOG_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_FRAIMLOG_H
#include <iostream>


struct FraimLog {
    uint32_t time;
    std::unordered_map<uint32_t, uint32_t> stopsWorkload;

    void show();

};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_FRAIMLOG_H
