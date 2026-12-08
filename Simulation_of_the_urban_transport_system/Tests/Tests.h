//
// Created by mac on 07.10.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TESTS_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TESTS_H
#include <vector>

#include "Data/Regions/Agglomeration/Agglomeration.h"

struct TestResult {
    bool isCorrect;
    std::string message;
};

struct TestOnData : TestResult {
    uint32_t dataSize;
};

struct PathFinderTest : TestOnData {
    uint32_t sNode;
    uint32_t eNode;
};

// Agglomeration readAgglomeration();


void RunTests();
void testRouteTimes();
void testMixedBoardingQueue();

void readNetworkTest();
void readAgglomerationTest();


void populationInitializerTest();
void demandGeneratorTest();
void findShortestPathTest();
void pathTimeCalculatorTest();
void populationScheduleGeneratorTest();

void transportInitializerTest();
void transportScheduleGeneratorTest();

// Проверка правильности полученного сетапа
// перед запуском Model
void setupBeforeModelTest();
void modelTest();

#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TESTS_H
