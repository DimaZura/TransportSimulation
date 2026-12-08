//
// Created by mac on 07.10.2026.
//

#include "Tests.h"

#include "Data/Transport/TransportNetwork/TransportNetwork.h"
#include "fstream"
#include "Engine/internal/DemandGenerator/DemandGenerator.h"
#include "Engine/internal/PathFinder/PathFinder.h"
#include "Engine/internal/PopulationInitializer/PopulationInitializer.h"
#include "Engine/internal/TransportInitializer/TransportInitializer.h"
#include <iostream>
#include <vector>
#include <string>
#include <stdexcept>

#include "TestsRunner.h"
#include "Engine/internal/Model/Model.h"
#include "Engine/internal/PathTimeCalculator/PathTimeCalculator.h"
#include "Engine/internal/PopulationScheduleGenerator/PopulationScheduleGenerator.h"
#include "Engine/internal/TransportScheduleGenerator/TransportScheduleGenerator.h"




// тест на чтение конфигурации сети
void readNetworkTest() {
    auto funcTestsDirection = std::string(TEST_DIRECTION) + "/data/" + __FUNCTION__;

    // Предполагается, что структура называется TestResult (в единственном числе)
    // Если у вас жестко TestResults, замените тип в векторе обратно
    std::vector<TestResult> results{
            {true,  "Корректный файл"},
            {false, "Файл отсутствует"},
            {false, "Пропускная способность заполнена не целиком"},
            {false, "Координаты узла заданы не корректно"},
            {false, "Указанно количество узлов превышает перечисленное"},
            {false, "Замечен повторяющийся ID узла"},
            {false, "Замечен повторяющийся ID линии"},
            {false, "Одна из линий не содержит узлов"},
            {false, "Сеть не содержит линий"}       // TODO сделать положительным тестом и обработать дальнейшие взаимодействие
        };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    // Вызываем обновленный runTests без параметров <...>
    // Захватываем funcTestsDirection через [=] или [&]
    runTests(results, [&](int i, const TestResult& test) {
        // Логика работы с файлом теперь живет прямо здесь
        auto fileDirection = funcTestsDirection + "/" + std::to_string(i) + "/network.txt";
        std::ifstream fin(fileDirection);

        // Если файл не открылся, а мы ожидали, что он должен быть (тест корректный),
        // можно выбросить исключение, чтобы runTests зафиксировал падение.
        // Но если тест проверяет поведение при отсутствии файла, read() сам должен выбросить ошибку.

        TransportNetwork network;
        network.read(fin);
    });

    // сделать тесты и bool результатом
    // для бэка, view, VC
    // без заглушек
    // для вью сравнивать из файла
}


// Тест чтения агломерации
void readAgglomerationTest() {
    auto funcTestsDirection = std::string(TEST_DIRECTION) + "/data/" + __FUNCTION__;

    std::vector<TestResult> results{
        {true, "Корректный файл"},
        {false, "Файл отсутствует"},
        {false, "Предложенная сетка районов меньше числа перечисленных районов"},
        {false, "Предложенная сетка районов больше числа перечисленных районов"},
        {false, "Перечислены не все параметры района"},
        {false, "Замечен повторяющийся ID региона"},
        {false, "Файл содержит 0 регионов"}
    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(results, [&](int i, const TestResult& test) {
        auto fileDirection = funcTestsDirection + "/" + std::to_string(i) + "/agg.txt";
        std::ifstream fin(fileDirection);

        Agglomeration agg;

        agg.read(fin);
    });
}


// Тест проверки модуля Engine/internal/PathFinder
void findShortestPathTest() {
    std::vector<PathFinderTest> tests{
        {true, "Корректный тест", 0, 4, 6},
    {true, "Корректный тест", 1, 1, 99},

        {false, "Взят несуществующий ID региона", 1, 1, 105},
    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(tests, [&](int i, const PathFinderTest& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/network.txt";

        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);

        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        PathFinder pathFinder(&agg, &network);

        TransportPath path = pathFinder.findPath(test.sNode, test.eNode);
        // path.compressPath();
        path.show();
    });
}



void populationInitializerTest() {
    auto funcTestsDirection = std::string(TEST_DIRECTION) + "/data/" + __FUNCTION__;

    std::vector<TestResult> tests{
        {true, "Корректный тест"},
        {false, "Отсутствие жилых регионов"},
        {false, "Размер агломерации - одна клетка"}
        };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(tests, [&](int i, const TestResult& test) {
        auto aggDataDirection = funcTestsDirection + "/" + std::to_string(i) + "/agg.txt";

        std::ifstream fin_agg(aggDataDirection);

        Agglomeration agg(fin_agg);

        std::vector<std::shared_ptr<Human>> people;
        PopulationInitializer populationInitializer(&agg);

        populationInitializer.initializePopulation(people);

        if (test.isCorrect) {
            uint32_t residents = 0;
            const auto& regions = agg.getRegions();
            for (auto& regionVec : regions) {
                for (auto& region : regionVec) {
                    residents += region.getResidentsCount();
                }
            }

            if (residents != people.size()) {
                std::cout << RED << "Число созданных агентов отличается от указанной вместимости" << RESET << std::endl;
            }

        }
    });
}

void transportInitializerTest() {
    auto funcTestsDirection = std::string(TEST_DIRECTION) + "/data/" + __FUNCTION__;

    std::vector<TestResult> tests{
            {true, "Корректный тест"},
    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(tests, [&](int i, const TestResult& test) {
        auto netDataDirection = funcTestsDirection + "/" + std::to_string(i) + "/network.txt";

        std::ifstream fin_net(netDataDirection);

        TransportNetwork network(fin_net);

        TransportInitializer transportInitializer(&network);
        std::vector<std::shared_ptr<Transport>> transports;

        transportInitializer.initializeTransport(transports);
    });
}

void demandGeneratorTest() {
    std::vector<TestResult> tests{
        {true, "Корректный тест"},
        {true, "Рабочих мест меньше чем людей"}
        };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(tests, [&](int i, const TestResult& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(i) + "/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(i) + "/network.txt";

        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);

        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        PopulationInitializer populationInitializer(&agg);
        DemandGenerator demandGenerator(&agg, &network);

        std::vector<std::shared_ptr<Human>> people;
        populationInitializer.initializePopulation(people);
        demandGenerator.start(people);

        if (test.isCorrect) {
            uint32_t residents = 0;
            const auto& regions = agg.getRegions();


        }
    });
}

void pathTimeCalculatorTest() {
    std::vector<PathFinderTest> tests{
        {true, "Корректный тест", 0, 0, 4},
        {true, "Корректный тест", 0, 4,0},

    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(tests, [&](int i, const PathFinderTest& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/network.txt";

        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);

        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        PathFinder pathFinder(&agg, &network);
        PathTimeCalculator pathTimeCalculator(agg, network);

        TransportPath path = pathFinder.findPath(test.sNode, test.eNode);
        path.show();
        uint32_t time = pathTimeCalculator.calculatePathTime(path, network);
        std::cout << "time: " << time << std::endl;
    });
}

// Тест на генерацию расписания населения
// Моуль тестирования - PopulationScheduleGenerator
// Исходные данные:
//  @TranportNetwork
//  @Aggloneration
// Задача:
//  Проверить правильность расписания
//  выданного населению агломерации
void populationScheduleGeneratorTest() {
    std::vector<TestOnData> tests{
        {true, "Корректный тест", 0},
        // {true, "Корректный тест", 1},
    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(tests, [&](int i, const TestOnData& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/network.txt";

        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);

        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        PopulationInitializer populationInitializer(&agg);
        DemandGenerator demandGenerator(&agg, &network);
        PopulationScheduleGenerator populationScheduleGenerator(agg, network);

        std::vector<std::shared_ptr<Human>> people;
        populationInitializer.initializePopulation(people);
        demandGenerator.start(people);
        populationScheduleGenerator.start(people);

        // std::cout << ECHO_STYLE << "People\n";
        // for (auto& human : people) {
        //     human.show();
        // }
        // std::cout << RESET << std::endl;
    });
}

// Тест на генерацию расписания транспорта
// Моуль тестирования - TransportScheduleGenerator
// Исходные данные:
//  @TranportNetwork
//  @Aggloneration
// Задача:
//  Проверить правильность расписания
//  выданного тренспорту агломерации
void transportScheduleGeneratorTest() {
    std::vector<TestOnData> tests{
            {true, "Корректный тест", 0},
            // {true, "Корректный тест", 1},
        };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(tests, [&](int i, const TestOnData& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/network.txt";

        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);

        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);


        TransportInitializer transportInitializer(&network);
        TransportScheduleGenerator transportScheduleGenerator;

        std::vector<std::shared_ptr<Transport>> transports;
        transportInitializer.initializeTransport(transports);
        transportScheduleGenerator.start(transports);

        for (auto& transport : transports) {
            transport->show();
        }

    });
}

// Проводятся все операции перед запуском Модели
// Задача - проверить корректность выходных данных
void setupBeforeModelTest() {
    std::vector<TestOnData> tests{
        {true, "Корректный тест", 2},
    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(tests, [&](int i, const TestOnData& test) {
        // Считывание файлов и создание объектов конфигурации
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/network.txt";

        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);

        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        // Создание и окончательная инициализация агентов транспорта
        TransportInitializer transportInitializer(&network);
        TransportScheduleGenerator transportScheduleGenerator;

        std::vector<std::shared_ptr<Transport>> transports;
        transportInitializer.initializeTransport(transports);
        transportScheduleGenerator.start(transports);


        // Создание и окончательная инициализация агентов людей
        PopulationInitializer populationInitializer(&agg);
        DemandGenerator demandGenerator(&agg, &network);
        PopulationScheduleGenerator populationScheduleGenerator(agg, network);

        std::vector<std::shared_ptr<Human>> people;
        populationInitializer.initializePopulation(people);
        demandGenerator.start(people);
        populationScheduleGenerator.start(people);

        // Проверка полученных результатов
        // Отображение транспорта
        std::cout << BOLD_YELLOW << "Транспорт:" << RESET << std::endl;
        for (auto& transport : transports) {
            transport->show();
            std::cout << "------------------\n";
        }
        std::cout << BOLD_YELLOW << "------------------------------------" << RESET << std::endl;
        std::cout << '\n';
        // Отображение населения
        std::cout << BOLD_YELLOW << "Население:" << RESET << std::endl;

        for (auto& human : people) {
            human->show();
            std::cout << "------------------\n";
        }
        std::cout << '\n';
    });
}

// Тест модели симуляции сети
// Моуль тестирования - Model
// Исходные данные:
//  @TranportNetwork
//  @Aggloneration
// Задача:
//  Проверить корректрость работы модел
//  1. правильность взаимодействия агентов друг с другов
//  2. корректность созранения фреймов времени
//  3. проверка особых случаев исключений
//  4. обработка случаев исключений
//  (пример: если к концк симуляции не все фгенты завершили путь)
void modelTest() {
    std::vector<TestOnData> tests{
            // {true, "Корректный тест", 0},
            {true, "Корректный тест", 2},
        };

    runTests(tests, [&](int i, const TestOnData& test) {
        // Считывание файлов и создание объектов конфигурации
       auto aggDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/agg.txt";
       auto netDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/network.txt";

       std::ifstream fin_agg(aggDataDirection);
       std::ifstream fin_net(netDataDirection);

       Agglomeration agg(fin_agg);
       TransportNetwork network(fin_net);

       // Создание и окончательная инициализация агентов транспорта
       TransportInitializer transportInitializer(&network);
       TransportScheduleGenerator transportScheduleGenerator;

       std::vector<std::shared_ptr<Transport>> transports;
       transportInitializer.initializeTransport(transports);
       transportScheduleGenerator.start(transports);


       // Создание и окончательная инициализация агентов людей
       PopulationInitializer populationInitializer(&agg);
       DemandGenerator demandGenerator(&agg, &network);
       PopulationScheduleGenerator populationScheduleGenerator(agg, network);

       std::vector<std::shared_ptr<Human>> people;
       populationInitializer.initializePopulation(people);
       demandGenerator.start(people);
       populationScheduleGenerator.start(people);

        std::vector<std::shared_ptr<BaseAgent>> agents;

        agents.reserve(people.size() + transports.size());
        for (auto& transport : transports) {
            agents.push_back(transport);
            std::cout << transport->getWaitFor() << std::endl;

        }
        std::cout << '\n';
        for (auto& human : people) {
            agents.push_back(human);
            std::cout << human->getWaitFor() << std::endl;
        }

        Model model(agents, agg, network);

    });
}


// Запуск всех тестов
void RunTests() {
    // Тесты на чтение
    readNetworkTest();
    readAgglomerationTest();

    // Тесты на генерацию объектов населения
    populationInitializerTest();
    demandGeneratorTest();
    findShortestPathTest();
    pathTimeCalculatorTest();
    populationScheduleGeneratorTest();

    // Тесты на генерацию объектов транспорта
    transportInitializerTest();
    transportScheduleGeneratorTest();

    // Тест модели симуляции
    // modelTest();
}