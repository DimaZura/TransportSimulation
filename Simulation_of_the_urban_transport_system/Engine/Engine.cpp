//
// Created by mac on 18.09.2026.
//

#include "Engine.h"

#include <iostream>
#include <fstream>
#include "global.h"

#include "internal/DemandGenerator/DemandGenerator.h"
#include "internal/Model/Model.h"
#include "internal/PopulationInitializer/PopulationInitializer.h"
#include "internal/PopulationScheduleGenerator/PopulationScheduleGenerator.h"
#include "internal/TransportInitializer/TransportInitializer.h"
#include "internal/TransportScheduleGenerator/TransportScheduleGenerator.h"


ResultLog Engine::start(StartConfig startConfig) {
    std::cout << "Engine начал работу" << std::endl;
    TransportNetwork network;
    Agglomeration agg;

    /// Считывание конфигурации
    std::ifstream finNetwork(startConfig.fileNameNetwork);
    std::ifstream finAgg(startConfig.fileNameAgglomeration);
    if (!finNetwork.is_open() || !finAgg.is_open()) {
        std::cout << "Unable to open file" << std::endl;
        throw std::runtime_error("Unable to open file");
    }
    network.read(finNetwork);
    agg.read(finAgg);

    /// Создание объектов инициализации
    /// 1. Для Human
    PopulationInitializer populationInitializer(&agg);
    DemandGenerator demandGenerator(&agg, &network);
    PopulationScheduleGenerator populationScheduleGenerator(agg, network);

    /// 2. Для Transport
    TransportInitializer transportInitializer(&network);
    TransportScheduleGenerator transportScheduleGenerator;


    // std::cout << "Отображение исходных данных\n";
    // network.show();
    // agg.show();
    // std::cout << "Отображение исходных данных - конец\n";

    /// 1. назначение агентам Людей
    std::vector<std::shared_ptr<Human>> people;
    populationInitializer.initializePopulation(people);
    demandGenerator.start(people);
    populationScheduleGenerator.start(people);

    // std::cout << "Отображение людей\n";
    // for (auto& human : people) {
    //     human->show();
    // }

    /// 2. назначение агентам Транспорта
    std::vector<std::shared_ptr<Transport>> transports;
    transportInitializer.initializeTransport(transports);
    transportScheduleGenerator.start(transports);

    std::cout << "Завершение инициализации начальных данных" << std::endl;
    
    // std::cout << "Отображение транспорта\n";
    // for (auto& transport : transports) {
    //     transport->show();
    // }

    std::vector<std::shared_ptr<BaseAgent>> agents;
    agents.reserve(people.size() + transports.size());
    for (auto& transport : transports) {
        agents.push_back(transport);

    }
    for (auto& human : people) {
        agents.push_back(human);
    }

    /// запуск моделирования
    Model model(agents, agg,network);
    ModelData mData = model.start();


    /// Проверка корректности завершения
    for (const auto& human : people) {
        if (human->getState() != HumanState::HOME) {
            std::cout << "агент " << human->getId() << " не достиг дома" << std::endl;
        }
    }
    /// заолнение лога результата
    ResultLog resultLog;

    resultLog.stopsWorkload = mData.stopsWorkload;


    return resultLog;
}



