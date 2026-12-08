//
// Created by mac on 18.09.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_GLOBAL_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_GLOBAL_H

#include <cstdint>
#include <iostream>
#include <ostream>
#include <vector>

/// Устаревшие директории
// inline const char* FILENAME_AGG = "/Users/mac/progects/MAI/semester_5/Simulation_of_the_urban_transport_system/Tests/data/1/agg.txt";
// inline const char* FILENAME_NETWORK = "./Simulation_of_the_urban_transport_system/Tests/data/1/network.txt";
// inline const char* FILENAME_RESULT = "/Users/mac/progects/MAI/semester_5/Simulation_of_the_urban_transport_system/Result";


const uint8_t REGION_TYPES = 3;

enum class RegionType: uint8_t {
    Residential,
    Working,
    Educational,
};


const uint8_t TRANSPORT_TYPES = 5;

enum class TransportType : uint8_t {
    Road,
    Train,
    Metro,
    Bus,
    Walk
};
namespace TransportConfig {
    inline constexpr std::array<uint32_t, TRANSPORT_TYPES> transportSpeed = {
        50,
        60,
        80,
        40,
        4
    };

    inline constexpr std::array<uint32_t, TRANSPORT_TYPES> transportCapacity = {
        4,
        150,
        400,
        100,
        1,
    };
}

enum class AgetState : uint8_t {
    Move,
    StayOnPlace,

};

#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_GLOBAL_H

