//
// Created by mac on 09.11.2026.
//

#include "AgentsTests.h"
#include "../TestsRunner.h"
#include "Data/Agent/Agent.h"
#include "Data/Regions/Agglomeration/Agglomeration.h"
#include "Data/Transport/TransportNetwork/TransportNetwork.h"
#include <fstream>

#include "Data/AgglomerationContext/AgglomerationContext.h"

void AgentsTests::humanIsItNextNodeTest() {

    std::vector<HumanIsItNextNodeTestData> results {
        {true, "Корректный",
                {{0,2,4}, {0, 0}, {true,true}},
                1, 4, true},
        {true, "Корректный",
                {{0,2,4}, {0, 0}, {true,true}},
                0, 2, true},
        {true, "Некорректный",
                 {{0,2,4}, {0, 0}, {true,true}},
                0, 4, false},
        {true, "Некорректный",
                 {{0,2,4}, {0, 0}, {true,true}},
                1, 2, false},
        {true, "Некорректный",
                {{0,2,4}, {0, 0}, {true,true}},
                2, 4, false},

    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(results, [&](int i, const HumanIsItNextNodeTestData& test) {
        Human human;
        human.setPath(test.path);
        human.setCurrentIndexOfPath(test.currentIndexOfPath);

        bool isItNextNode = human.isItNextNode(test.interestingNode);

        assertTest(test.result , isItNextNode,
            test.message + " [Проверка результат работы метода]");

    });
}

void AgentsTests::humanIsItSuitableTransport() {

    std::vector<HumanIsItSuitableTransportData> results {
        {true, "Корректный",
            {{0,2,4}, {0, 0}, {true,true}},
            1, 0, true, true},
        {true, "Корректный",
            {{0,2,4}, {0, 0}, {true,true}},
            1, 0, false, false},
    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(results, [&](int i, const HumanIsItSuitableTransportData& test) {
        Human human;
        human.setPath(test.path);
        human.setCurrentIndexOfPath(test.currentIndexOfPath);
        human.setState(HumanState::WAIT_FOR_TRANSPORT);

        bool isItNextNode = human.isItSuitableTransport(test.interestingLineId, test.interestingDirection);

        assertTest(test.result , isItNextNode,
            test.message + " [Проверка результат работы метода]");

    });
}

std::unordered_map<uint32_t, TransportStop> createStops(Agglomeration& agg, TransportNetwork& network) {
    std::unordered_map<uint32_t, TransportStop> mockTransportStops;

    for (auto netwNode : network.getNodes()) {
        uint32_t regId = agg.getRegionId(netwNode.x, netwNode.y);
        auto capacity = netwNode.getCapacity();
        mockTransportStops.insert({regId, TransportStop(regId, capacity)});
    }

    return mockTransportStops;
}


void AgentsTests::humanStepTest() {

        std::vector<HumanStepTestData> results {
        // --- 1. HOME -> WALK ---
        // Агент дома в регионе 1 (жилой), идет пешком в регион 0
        {
            true, "HOME -> WALK: Из дома выходит на пеший маршрут", 0,
            {{1, 0, 5}, {-1, 0}, {true, true}},
            0,
            HumanState::HOME,
            {},
            HumanState::WALK,
            true
        },

        // --- 2. HOME -> WAIT_FOR_TRANSPORT ---
        // Агент дома в регионе 0 (жилой + есть остановка), садится на линию 0 до региона 5
        {
            true, "HOME -> WAIT_FOR_TRANSPORT: Из дома сразу встает на остановку (линия 0)", 0,
            {{0, 5}, {0}, {true}},
            0,
            HumanState::HOME,
            {},
            HumanState::WAIT_FOR_TRANSPORT,
            false
        },

        // --- 3. WALK -> WALK ---
        // Агент идет пешком: 1 -> 4 -> 7. Находится на индексе 1 (регион 4), дальше пешком в 7
        {
            true, "WALK -> WALK: Пеший агент продолжает идти пешком", 0,
            {{1, 4, 7}, {-1, -1}, {true, true}},
            1,
            HumanState::WALK,
            {},
            HumanState::WALK,
            true
        },

        // --- 4. WALK -> WAIT_FOR_TRANSPORT ---
        // Агент шел пешком 4 -> 7, дошел до остановки в регионе 7 и пересаживается на линию 1 (7 -> 0)
        {
            true, "WALK -> WAIT_FOR_TRANSPORT: Дошел до остановки и встал в очередь (линия 1)", 0,
            {{4, 7, 0}, {-1, 1}, {true, false}},
            1,
            HumanState::WALK,
            {},
            HumanState::WAIT_FOR_TRANSPORT,
            false
        },

        // --- 5. WALK -> WORK ---
        // Агент дошел пешком 4 -> 5 до рабочего региона 5 (резидентов 0, есть рабочие места)
        // Примечание: путь не закончен (дальше пойдет обратно домой 5 -> 4 -> 1)
        {
            true, "WALK -> WORK: Агент пришел на работу и начал смену", 0,
            {{1, 4, 5, 4, 1}, {-1, -1, -1, -1}, {true, true, false, false}},
            2, // Индекс 2 (регион 5 — работа)
            HumanState::WALK,
            {{5, 18*60, HumanState::WORK}},
            HumanState::WORK,
            true // Засыпает в куче на время рабочей смены
        },

        // --- 6. WORK -> WALK ---
        // Рабочая смена в регионе 5 окончена, агент выходит пешком в регион 4
        {
            true, "WORK -> WALK: С работы выходит на пеший маршрут домой", 0,
            {{1, 4, 5, 4, 1}, {-1, -1, -1, -1}, {true, true, false, false}},
            2, // Индекс 2 (регион 5), следующее ребро -1 (5 -> 4)
            HumanState::WORK,
            {},
            HumanState::WALK,
            true
        },

        // --- 7. WORK -> WAIT_FOR_TRANSPORT ---
        // Рабочая смена в регионе 5 окончена, прямо там есть остановка линии 0 (5 -> 0)
        {
            true, "WORK -> WAIT_FOR_TRANSPORT: С работы сразу на остановку (линия 0)", 0,
            {{0, 5, 0}, {0, 0}, {true, false}},
            1, // Индекс 1 (регион 5), следующее ребро линия 0 в обратном направлении (false)
            HumanState::WORK,
            {},
            HumanState::WAIT_FOR_TRANSPORT,
            false
        },

        // --- 8. WALK -> HOME (Финал маршрута) ---
        // Агент вернулся домой в регион 1, индекс пути последний (конец вектора nodes)
        {
            true, "WALK -> HOME: Агент вернулся домой (финал дневного маршрута)", 0,
            {{1, 0, 1}, {-1, -1}, {true, false}},
            2, // Индекс 2 (последний узел в пути)
            HumanState::WALK,
            {},
            HumanState::HOME,
            false
        },

        // --- 9. ПАССИВНЫЕ СОСТОЯНИЯ (Защита от ложного срабатывания) ---
        {
            true, "WAIT_FOR_TRANSPORT: Пассивное ожидание на остановке", 0,
            {{0, 5}, {0}, {true}},
            0,
            HumanState::WAIT_FOR_TRANSPORT,
            {},
            HumanState::WAIT_FOR_TRANSPORT,
            false
        },
        {
            true, "IN_TRANSPORT: Пассивная поездка внутри транспорта", 0,
            {{0, 5}, {0}, {true}},
            0,
            HumanState::IN_TRANSPORT,
            {},
            HumanState::IN_TRANSPORT,
            false
        },

        // --- 9. ЯКОРНЫЕ ТОЧКИ  ---
        // --- 9.1 РАБОТА В РЕГИОНЕ ДОМА ---
        {
            true, "HOME -> WORK: работа в регионе дома ", 0,
            {{0}, {}, {}},
            0,
            HumanState::HOME,
            {{0,18*60, HumanState::WORK}},
            HumanState::WORK,
            true
        },
        {
            true, "WORK -> HOME: работа в регионе дома", 0,
            {{0}, {}, {}},
            0,
            HumanState::WORK,
            {},
            HumanState::HOME,
            false
        }


    };


    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(results, [&](int i, const HumanStepTestData& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/network.txt";

        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);

        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        // СОЗДАНИЕ ОСТАНОВОК
        std::unordered_map<uint32_t, TransportStop> mockTransportStops = createStops(agg, network);
        MinHeap mockMinHeap;

        AgglomerationContext context(agg, network, mockMinHeap, mockTransportStops);

        // Защита от bad_weak_ptr: создаем через make_shared
        auto human = std::make_shared<Human>();
        human->setPath(test.path);
        human->setCurrentIndexOfPath(test.currentIndexOfPath);
        human->setState(test.state);
        human->setCurrentRegion(test.path.nodes[test.currentIndexOfPath]);

        for (auto& anchor : test.anchors) {
            human->addPathAnchor(anchor.regionId, anchor.time, anchor.state);
        }

        // Вызов тестируемого метода
        bool heapResult = human->step(context);

        // --- БЛОК АССЕРТОВ (assertTest) ---

        // 1. Проверяем корректность переключения стейт-машины HumanState
        assertTest(static_cast<int>(test.expectedState), static_cast<int>(human->getState()),
                   test.message + " [Проверка результирующего состояния агента]");

        // 2. Проверяем возвращаемый bool флаг (сигнал для возврата в minHeap)
        assertTest(test.expectedFuncValue, heapResult,
                   test.message + " [Проверка сигнального флага для minHeap]");
    });
}

void AgentsTests::transportAddPassengerTest() {

    std::vector<TransportAddPassengerTestData> results {
        // --- ТЕСТ 1: Успешная посадка в пустой автобус ---
        {
            true, "Посадка успешна", 0,
            TransportType::Bus, 50, 0, HumanState::WAIT_FOR_TRANSPORT,
            true, 1
        },
        // --- ТЕСТ 1: Успешная посадка в полупустой автобус ---
        {
            true, "Посадка успешна", 0,
            TransportType::Bus, 50, 10, HumanState::WAIT_FOR_TRANSPORT,
            true, 11
        },
        // --- ТЕСТ 3: Отказ в посадке из-за переполнения транспорта ---
        {
            true, "Транспорт переполнен",  0,
            TransportType::Bus, 1, 1, HumanState::WAIT_FOR_TRANSPORT,
            false, 1
        }
    };
    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(results, [&](int i, const TransportAddPassengerTestData& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/network.txt";

        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);

        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        std::unordered_map<uint32_t, TransportStop> TransportStops;
        MinHeap mockMinHeap;
        AgglomerationContext context(agg, network, mockMinHeap, TransportStops);

        // 1. Создаем и настраиваем транспортное средство
        Transport transport(0, test.transportType);
        transport.setCapacity(test.capacity);

        // Заполняем транспорт "фантомными" пассажирами, если тест требует начальной загрузки
        for (uint32_t p = 0; p < test.initialPassengerCount; ++p) {
            auto dummy = std::make_shared<Human>();
            transport.addPassenger(dummy);
        }

        // 2. Создаем тестируемого пассажира через make_shared
        auto testHuman = std::make_shared<Human>();
        testHuman->setState(test.passengerState);

        // 3. Выполняем тестирование метода посадки
        bool actualAddResult = transport.addPassenger(testHuman);

        // --- БЛОК АССЕРТОВ (assertTest) ---

        // 1. Проверяем возвращаемый методм bool результат (удалось посадить или нет)
        assertTest(test.expectedAddResult, actualAddResult,
                   test.message + " [Проверка возвращаемого значения addPassenger]");

        // 2. Проверяем итоговое количество пассажиров в векторе салона транспорта
        assertTest(test.expectedFinalCount, static_cast<size_t>(transport.getPassengersCount()),
                   test.message + " [Проверка изменения числа пассажиров в салоне]");
    });
}

void AgentsTests::transportRemovePassengerTest() {

    std::vector<TransportRemovePassengerTestData> results {
        // --- ТЕСТ 1: Успешное удаление пассажира по его ID ---
        {
            true, "Пассажир найден и удален", 0,
            3, true,true,
            2
        },

        // --- ТЕСТ 2: Попытка удаления несуществующего пассажира ---
        {
            true, "Пассажир не найден", 0,
            2, false, false,
            2
        }
    };


    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(results, [&](int i, const TransportRemovePassengerTestData& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/network.txt";

        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);

        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        std::unordered_map<uint32_t, TransportStop> TransportStops;
        MinHeap mockMinHeap;
        AgglomerationContext context(agg, network, mockMinHeap, TransportStops);

        // Создаем транспорт (он заберет первый свободный ID из сквозного счетчика)
        Transport transport(0, TransportType::Bus);

        /// ЗАМЕЧАНИЕ ---
        ///     генерация id происходит автоматически на уровне BaseAgent
        ///     поэтому и люди и транспорт имееют сквозную нумерацию
        ///     первый созданный наследник BaseAg будет иметь id = 0 второй id = 1 ...

        std::vector<std::shared_ptr<Human>> createdHumans;


        // Наполняем транспорт пассажирами
        for (size_t i = 0; i < test.passengersCount; i++) {
            auto human = std::make_shared<Human>();

            // Фиксируем, под каким индексом в нашем векторе лежит человек с искомым ID
            transport.addPassenger(human);
            createdHumans.push_back(human);
        }

        int32_t vecIdRemovedHuman;
        uint32_t removedId;

        if (test.removedAgent) {
            vecIdRemovedHuman = test.passengersCount - 1;
            removedId = createdHumans[vecIdRemovedHuman]->getId();
        }
        else {
            vecIdRemovedHuman = test.passengersCount - 1;
            removedId = createdHumans[vecIdRemovedHuman]->getId()+1;
            vecIdRemovedHuman = -1;
        }


        // Вызываем тестируемый метод (теперь он возвращает строго типизированный ptr на Human)
        std::shared_ptr<Human> removedAgent = transport.removePassenger(removedId);

        // --- БЛОК АССЕРТОВ (assertTest) ---

        // 1. Проверяем итоговое количество пассажиров в салоне
        assertTest(test.expectedFinalCount, static_cast<size_t>(transport.getPassengersCount()),
                   test.message + " [Проверка изменения числа пассажиров]");

        // 2. Проверяем факт нахождения/ненахождения агента методом
        bool actualFound = (removedAgent != nullptr);
        assertTest(test.expectedFound, actualFound,
                   test.message + " [Проверка возврата указателя методом]");

        // 3. Если агент должен быть найден, проверяем совпадение адресов памяти (указателей)
        if (test.expectedFound) {
            bool isCorrectPointer = false;
            if (vecIdRemovedHuman != -1 && removedAgent == createdHumans[vecIdRemovedHuman]) {
                isCorrectPointer = true;
            }
            assertTest(true, isCorrectPointer,
                       test.message + " [Сверка адреса удаленного агента с добавленным]");
        }
    });
}


void AgentsTests::transportDischargePassengersAtNodeTest() {

    std::vector<TransportDischargePassengersAtNodeTestData> results {
        // --- ТЕСТ 1: Часть пассажиров выходит, часть остается ---
        {
            true, "Массовая высадка прошла успешно", 0,
            3, // Транспорт приехал на узел ID = 3
            {
                // Пассажир 1: едет с 1 на 3. Индекс пути 0, значит следующий узел (0+1) это 3. Должен ВЫЙТИ.
                {{1, 3, 5}, 0},
                // Пассажир 2: едет с 1 на 5 через 3. Индекс пути 0, следующий узел — 3. Должен ВЫЙТИ (при сжатом пути).
                {{1, 3, 5}, 0},
                // Пассажир 3: транзитный или пеший. Следующий узел пути — 7, а не 3. Должен ОСТАТЬСЯ.
                {{1, 7, 8}, 0}
            },
            2, // Ожидаем, что 2 пассажира выйдут
            1  // Ожидаем, что 1 пассажир останется в салоне
        },

        // --- ТЕСТ 2: Никто не выходит на этой остановке ---
        {
            true, "Никто не должен выйти", 0,
            4, // Транспорт приехал на узел ID = 4
            {
                {{0, 2, 5}, 0}, // Следующий узел 2, а не 4
                {{1, 3, 5}, 0}  // Следующий узел 3, а не 4
            },
            0, // Вышедших: 0
            2  // Осталось в салоне: 2
        }
    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(results, [&](int i, const TransportDischargePassengersAtNodeTestData& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/network.txt";

        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);

        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        std::unordered_map<uint32_t, TransportStop> TransportStops;
        MinHeap mockMinHeap;
        AgglomerationContext context(agg, network, mockMinHeap, TransportStops);

        // Создаем транспортное средство
        Transport transport(0, TransportType::Bus);

        // Наполняем салон пассажирами в соответствии с тестовым сценарием
        for (const auto& pData : test.initialPassengers) {
            auto human = std::make_shared<Human>();

            // Настраиваем минимально необходимую структуру пути для проверки isItNextNode
            TransportPath mockPath;
            mockPath.nodes = pData.nodes;
            // Заполняем векторы линий и направлений заглушками соразмерно ребрам
            mockPath.lineIds.assign(pData.nodes.size() - 1, 0);
            mockPath.directions.assign(pData.nodes.size() - 1, true);

            human->setPath(mockPath);
            human->setCurrentIndexOfPath(pData.currentIndexOfPath);
            // Выставляем состояние, будто они уже едут внутри
            human->setState(HumanState::IN_TRANSPORT);

            transport.addPassenger(human);
        }

        // Вызываем тестируемый метод массовой высадки
        std::vector<std::shared_ptr<Human>> dischargedList = transport.dischargePassengersAtNode(test.currentNodeId);


        // 1. Проверяем, что количество высаженных пассажиров строго соответствует ожидаемому
        assertTest(test.expectedDischargedCount, dischargedList.size(),
                   test.message + " [Количество высаженных]");

        // 2. Проверяем, что количество оставшихся в салоне строго соответствует ожидаемому
        assertTest(test.expectedRemainingCount, static_cast<size_t>(transport.getPassengersCount()),
            test.message + " [Осталось в салоне транспорта]");

        // 3. Глубокая точечная проверка: гарантируем, что высадили ИМЕННО тех людей,
        // у которых текущая точка совпадает со следующим целевым узлом
        for (const auto& dischargedHuman : dischargedList) {
            bool checkNode = dischargedHuman->isItNextNode(test.currentNodeId);
            assertTest(true, checkNode,
                       test.message + " [Валидация целевого узла высаженного пассажира (ID: " + std::to_string(dischargedHuman->getId()) + ")]");
        }
    });
}

void AgentsTests::transportStepMovementTest() {

    std::vector<TransportStepMovementTestData> results {
        // При выходе из депо
            {
                true, "Успешный выезд из депо",
                1,
                60 * 6,
                0,
                TransportType::Train,
                TransportState::IN_DEPO, 0,
                60 * 6,
                60 * 20,
                true,
                TransportState::ON_ROUTE, 1, true
            },
        // движение вдоль линии

            {
                true, "Разворот на крайней станции линии",
                1,
                60 * 12,
                1,
                TransportType::Train,
                TransportState::ON_ROUTE, 9,
                60 * 6,
                60 * 20,
                true,
                TransportState::ON_ROUTE, 8, false
            },
            {
                true, "Разворот на крайней станции линии [Движении в обратную сторону]",
                1,
                60 * 12,
                0,
                TransportType::Train,
                TransportState::ON_ROUTE, 0,
                60 * 6,
                60 * 20,
                false,
                TransportState::ON_ROUTE, 1, true
            },
            {
                true, "Завершение смены не на крайнем участке линии",
                1,
                60 * 21,
                0,
                TransportType::Train,
                TransportState::ON_ROUTE, 3,
                60 * 6,
                60 * 20,
                true,
                TransportState::RETURNING_TO_DEPO, 4, true
            },
            {
                true, "Завершение смены на конечной станции",
                1,
                60 * 21,
                0,
                TransportType::Train,
                TransportState::RETURNING_TO_DEPO, 9,
                60 * 6,
                60 * 20,
                true,
                TransportState::IN_DEPO, 9, true
            },
            {
                true, "Движение в обратном направлении",
                1,
                60 * 12,
                0,
                TransportType::Train,
                TransportState::ON_ROUTE, 4,
                60 * 6,
                60 * 20,
                false,
                TransportState::ON_ROUTE, 3, false
            },
    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(results, [&](int i, const TransportStepMovementTestData& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/" + std::to_string(test.dataSize) + "/network.txt";

        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);

        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        // Ручная инъекция тестовой линии в сеть, чтобы step() не упал из-за пустых векторов
        // Создаем линию с ID = 0 и маршрутом [1, 3, 5, 6]


        std::unordered_map<uint32_t, TransportStop> mockTransportStops;
        MinHeap mockMinHeap;
        AgglomerationContext context(agg, network, mockMinHeap, mockTransportStops);
        context.time = test.simulatedTime;

        // Создаем и конфигурируем тестируемый транспорт
        auto transport = std::make_shared<Transport>(test.lineId, test.transportType);
        transport->setCurrentIndexOfLine(test.currentIndexOfLine);
        transport->setExitFromDepo(test.exitFromDepo);
        transport->setEntranceToDepo(test.entranceToDepo);
        transport->setState(test.initialState);
        transport->setDirection(test.direction);

        // Вызываем тестируемый метод шага транспорта
        transport->step(context);

        // --- БЛОК АССЕРТОВ (assertTest) ---

        // 1. Проверяем корректность смены состояния транспорта (Депо / Маршрут)
        assertTest(uint32_t(test.expectedState), uint32_t(transport->getState()),
                   test.message + " [Проверка состояния транспорта]");

        // 2. Проверяем правильность перемещения индекса по линии маршрута
        assertTest(test.expectedIndex, transport->getCurrentIndexOfLine(),
                   test.message + " [Проверка продвижения по индексу линии]");

        assertTest(test.expectedDirection, transport->getDirection(),
                    test.message + " [Проверка ожидаемого направления]");
    });

}




///
/// АТОМАРНЫЕ МЕТОДЫ ТЕСТИРОВАНИЯ ШАГА ТРАНСПОРТА
///

void AgentsTests::passengerBoardingAlongTheCenterOfTheLine() {
        std::vector<TestResult> results {
            {true, "Проверка на корректность посадки"}
    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(results, [](int i, const TestResult& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/transportStepInteractionTest/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/transportStepInteractionTest/network.txt";
        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);
        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        // ПЕРЕМЕННЫЕ ОКРУЖЕНИЯ
        uint32_t time = 600;

        // СОЗДАНИЕ ОСТАНОВОК
        std::unordered_map<uint32_t, TransportStop> mockTransportStops = createStops(agg, network);

        // СОЗДАНИЕ ТРАНСПОРТА
        std::shared_ptr<Transport> transport = std::make_shared<Transport>();
        transport->setLineId(0);
        transport->setExitFromDepo(100);
        transport->setEntranceToDepo(1000);
        transport->setCapacity(50);
        transport->setCurrentIndexOfLine(1);
        transport->setDirection(true);
        transport->setState(TransportState::ON_ROUTE);
        transport->setTransportType(TransportType::Train);
        transport->setCurrentRegion(1);
        // СОЗДАНИЕ АГЕНТОВ
        auto& stop = mockTransportStops.at(1);

        // СОЗДАНИЕ АГЕНТОВ ДЛЯ ПОСАДКИ
        std::vector<std::shared_ptr<Human>> humansTrue;

        TransportPath universalPathTrue;
        universalPathTrue.nodes = {1, 3};
        universalPathTrue.lineIds = {0};
        universalPathTrue.directions = {true};

        for (int i = 0; i < 5; i++) {
            std::shared_ptr<Human> human = std::make_shared<Human>();
            human->setPath(universalPathTrue);
            human->setCurrentIndexOfPath(0);
            human->setState(HumanState::WAIT_FOR_TRANSPORT);

            humansTrue.push_back(human);
            stop.addPassenger(human, network.getLines()[0].type);
        }

        // СОЗДАНИЕ АГЕНТОВ С НЕ НА ЭТОТ ТРАНСПОРТ
        std::vector<std::shared_ptr<Human>> humansFalse;

        TransportPath universalPathFalse;
        universalPathFalse.nodes = {1, 0};
        universalPathFalse.lineIds = {0};
        universalPathFalse.directions = {false};

        for (int i = 0; i < 5; i++) {
            std::shared_ptr<Human> human = std::make_shared<Human>();
            human->setPath(universalPathFalse);
            human->setCurrentIndexOfPath(0);
            human->setState(HumanState::WAIT_FOR_TRANSPORT);

            humansFalse.push_back(human);
            stop.addPassenger(human, network.getLines()[0].type);
        }

        MinHeap mockMinHeap;
        AgglomerationContext context(agg, network, mockMinHeap, mockTransportStops);
        context.time = time;

        transport->step(context);

        assertTest(uint32_t(5), transport->getPassengersCount(),
                    test.message + " [Проверка числа пассажиров в транспорте]");

        // ПРОВЕРКА СОСТОЯНИЙ ЛЮДЕЙ
        // ДЛЯ ПОСАДКИ ДОЛЖНЫ БЫТЬ В ТРАНСПОРТЕ
        for (auto pass : humansTrue) {
            assertTest(uint32_t(HumanState::IN_TRANSPORT), uint32_t(pass->getState()),
            test.message + " [Проверка состояния оставшихся пассажира]");

            assertTest(uint32_t(0), pass->getCurrentRegion(),
            test.message + " [Проверка узла пассажира]");
        }

        // ТЕ ЧТО НЕ ДЛЯ ПОСАДКИ ДОЛЖНЫ БЫТЬ В ОЧЕРЕДИ
        for (auto pass : humansFalse) {
            assertTest(uint32_t(HumanState::WAIT_FOR_TRANSPORT), uint32_t(pass->getState()),
            test.message + " [Проверка состояния посаженных пассажира]");

            assertTest(uint32_t(0), pass->getCurrentRegion(),
            test.message + " [Проверка узла пассажира]");
        }

    });
}

void AgentsTests::arrivalAtAnEmptyStation() {
    std::vector<TestResult> results {
        {true, "Приезд пустого транспорта на пустую станцию"}
    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(results, [](int i, const TestResult& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/transportStepInteractionTest/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/transportStepInteractionTest/network.txt";
        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);
        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        // ПЕРЕМЕННЫЕ ОКРУЖЕНИЯ
        uint32_t time = 600;

        // СОЗДАНИЕ ОСТАНОВОК (все очереди изначально пусты)
        std::unordered_map<uint32_t, TransportStop> mockTransportStops = createStops(agg, network);

        // СОЗДАНИЕ ТРАНСПОРТА
        uint32_t initialIndex = 1;
        std::shared_ptr<Transport> transport = std::make_shared<Transport>();
        transport->setLineId(0);
        transport->setExitFromDepo(100);
        transport->setEntranceToDepo(1000);
        transport->setCapacity(50);
        transport->setCurrentIndexOfLine(initialIndex);
        transport->setDirection(true);
        transport->setState(TransportState::ON_ROUTE);
        transport->setTransportType(TransportType::Train);
        transport->setCurrentRegion(1);

        MinHeap mockMinHeap;
        AgglomerationContext context(agg, network, mockMinHeap, mockTransportStops);
        context.time = time;

        // ВЫПОЛНЕНИЕ ШАГА
        bool keepInHeap = transport->step(context);

        // ПРОВЕРКА РЕЗУЛЬТАТОВ
        assertTest(true, keepInHeap,
                   test.message + " [Транспорт должен остаться активным в куче]");

        assertTest(uint32_t(0), transport->getPassengersCount(),
                   test.message + " [В транспорте должно остаться 0 пассажиров]");

        assertTest(size_t(0), mockMinHeap.size(),
                   test.message + " [Ни один пассажир не должен попасть в кучу]");

        assertTest(uint32_t(TransportState::ON_ROUTE), uint32_t(transport->getState()),
                   test.message + " [Состояние транспорта должно остаться ON_ROUTE]");

        assertTest(initialIndex + 1, transport->getCurrentIndexOfLine(),
                   test.message + " [Транспорт должен продвинуться к следующей станции линии]");
    });
}

void AgentsTests::arrivalAtTerminalStation() {
    std::vector<TestResult> results {
        {true, "Приезд на крайнюю станцию, разворот и посадка 5 пассажиров"}
    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(results, [](int i, const TestResult& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/transportStepInteractionTest/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/transportStepInteractionTest/network.txt";
        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);
        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        // ПЕРЕМЕННЫЕ ОКРУЖЕНИЯ
        uint32_t time = 600;
        const auto& line = network.getLines()[0];
        uint32_t terminalIndex = static_cast<uint32_t>(line.route.size() - 1);
        uint32_t terminalNetNodeId = line.route[terminalIndex];
        uint32_t terminalRegionId = agg.getRegionId(
            network.getNodes()[terminalNetNodeId].x,
            network.getNodes()[terminalNetNodeId].y
        );

        // СОЗДАНИЕ ОСТАНОВОК
        std::unordered_map<uint32_t, TransportStop> mockTransportStops = createStops(agg, network);

        // СОЗДАНИЕ ТРАНСПОРТА (приехал на конечную в направлении true)
        std::shared_ptr<Transport> transport = std::make_shared<Transport>();
        transport->setLineId(0);
        transport->setExitFromDepo(100);
        transport->setEntranceToDepo(1000);
        transport->setCapacity(50);
        transport->setCurrentIndexOfLine(terminalIndex);
        transport->setDirection(true);
        transport->setState(TransportState::ON_ROUTE);
        transport->setTransportType(line.type);
        transport->setCurrentRegion(terminalRegionId);

        // СОЗДАНИЕ АГЕНТОВ НА КОНЕЧНОЙ СТАНЦИИ
        // Они едут в единственном возможном с этой станции направлении (false)
        uint32_t prevNetNodeId = line.route[terminalIndex - 1];
        uint32_t prevRegionId = agg.getRegionId(
            network.getNodes()[prevNetNodeId].x,
            network.getNodes()[prevNetNodeId].y
        );

        TransportPath universalPath;
        universalPath.nodes = {terminalRegionId, prevRegionId};
        universalPath.lineIds = {0};
        universalPath.directions = {false};

        auto& terminalStop = mockTransportStops.at(terminalRegionId);
        std::vector<std::shared_ptr<Human>> humans;
        for (int j = 0; j < 5; j++) {
            std::shared_ptr<Human> human = std::make_shared<Human>();
            human->setPath(universalPath);
            human->setCurrentIndexOfPath(0);
            human->setState(HumanState::WAIT_FOR_TRANSPORT);

            humans.push_back(human);
            terminalStop.addPassenger(human, line.type);
        }

        MinHeap mockMinHeap;
        AgglomerationContext context(agg, network, mockMinHeap, mockTransportStops);
        context.time = time;

        // ВЫПОЛНЕНИЕ ШАГА
        transport->step(context);

        // ПРОВЕРКА РЕЗУЛЬТАТОВ
        assertTest(false, transport->getDirection(),
                   test.message + " [Направление транспорта должно измениться на обратное (false)]");

        assertTest(uint32_t(5), transport->getPassengersCount(),
                   test.message + " [Транспорт должен забрать всех 5 пассажиров]");

        assertTest(size_t(0), static_cast<size_t>(terminalStop.getPassengersCount(line.type)),
                   test.message + " [Очередь на крайней станции должна опустеть]");

        assertTest(terminalIndex - 1, transport->getCurrentIndexOfLine(),
                   test.message + " [Транспорт должен отправиться к предыдущей станции линии]");

        for (const auto& pass : humans) {
            assertTest(uint32_t(HumanState::IN_TRANSPORT), uint32_t(pass->getState()),
                       test.message + " [Состояние пассажира должно стать IN_TRANSPORT]");
        }
    });
}
void AgentsTests::departureFromDepoAtTerminalStation() {
    std::vector<TestResult> results {
        {true, "Выезд из депо (старт с узла 1 в направлении узла 2) и посадка 5 пассажиров"}
    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(results, [](int i, const TestResult& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/transportStepInteractionTest/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/transportStepInteractionTest/network.txt";
        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);
        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        // ПЕРЕМЕННЫЕ ОКРУЖЕНИЯ
        uint32_t time = 360; // Время выезда из депо
        const auto& line = network.getLines()[0];

        uint32_t startIndex = 1; // Стартовый узел линии (id: 1)
        uint32_t nextIndex = 2;  // Целевой узел линии (id: 2)

        uint32_t startNetNodeId = line.route[startIndex];
        uint32_t startRegionId = agg.getRegionId(
            network.getNodes()[startNetNodeId].x,
            network.getNodes()[startNetNodeId].y
        );

        uint32_t nextNetNodeId = line.route[nextIndex];
        uint32_t nextRegionId = agg.getRegionId(
            network.getNodes()[nextNetNodeId].x,
            network.getNodes()[nextNetNodeId].y
        );

        // СОЗДАНИЕ ОСТАНОВОК
        std::unordered_map<uint32_t, TransportStop> mockTransportStops = createStops(agg, network);

        // СОЗДАНИЕ ТРАНСПОРТА (в депо, стартует с индекса 1)
        std::shared_ptr<Transport> transport = std::make_shared<Transport>();
        transport->setLineId(0);
        transport->setExitFromDepo(360);
        transport->setEntranceToDepo(1200);
        transport->setCapacity(50);
        transport->setCurrentIndexOfLine(startIndex);
        transport->setDirection(true);
        transport->setState(TransportState::IN_DEPO);
        transport->setTransportType(line.type);
        transport->setCurrentRegion(startRegionId);

        // СОЗДАНИЕ АГЕНТОВ НА СТАНЦИИ 1 (едут в узел 2 в направлении true)
        TransportPath universalPath;
        universalPath.nodes = {startRegionId, nextRegionId};
        universalPath.lineIds = {0};
        universalPath.directions = {true};

        auto& startStop = mockTransportStops.at(startRegionId);
        std::vector<std::shared_ptr<Human>> humans;
        for (int j = 0; j < 5; j++) {
            std::shared_ptr<Human> human = std::make_shared<Human>();
            human->setPath(universalPath);
            human->setCurrentIndexOfPath(0);
            human->setState(HumanState::WAIT_FOR_TRANSPORT);

            humans.push_back(human);
            startStop.addPassenger(human, line.type);
        }

        MinHeap mockMinHeap;
        AgglomerationContext context(agg, network, mockMinHeap, mockTransportStops);
        context.time = time;

        // ВЫПОЛНЕНИЕ ШАГА
        transport->step(context);

        // ПРОВЕРКА РЕЗУЛЬТАТОВ
        assertTest(uint32_t(TransportState::ON_ROUTE), uint32_t(transport->getState()),
                   test.message + " [Состояние транспорта должно измениться на ON_ROUTE]");

        assertTest(uint32_t(5), transport->getPassengersCount(),
                   test.message + " [Транспорт должен забрать всех 5 пассажиров на узле 1]");

        assertTest(size_t(0), static_cast<size_t>(startStop.getPassengersCount(line.type)),
                   test.message + " [Очередь на станции 1 должна опустеть]");

        assertTest(nextIndex, transport->getCurrentIndexOfLine(),
                   test.message + " [Транспорт должен переместиться к индексу 2]");

        for (const auto& pass : humans) {
            assertTest(uint32_t(HumanState::IN_TRANSPORT), uint32_t(pass->getState()),
                       test.message + " [Состояние пассажира должно стать IN_TRANSPORT]");
        }
    });
}
void AgentsTests::boardingWhileReturningToDepoNotAtDepoStation() {
    std::vector<TestResult> results {
        {true, "Посадка попутных пассажиров при следовании в депо на промежуточной станции"}
    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(results, [](int i, const TestResult& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/transportStepInteractionTest/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/transportStepInteractionTest/network.txt";
        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);
        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        // ПЕРЕМЕННЫЕ ОКРУЖЕНИЯ
        uint32_t time = 1250; // Время после окончания смены (entranceToDepo = 1200)
        const auto& line = network.getLines()[0];

        uint32_t currentIndex = 1; // Промежуточный узел (id: 1)
        uint32_t nextIndex = 2;    // Следующий узел по пути к депо (id: 2)
        uint32_t prevIndex = 0;    // Узел в обратном направлении (id: 0)

        uint32_t currentNetNodeId = line.route[currentIndex];
        uint32_t currentRegionId = agg.getRegionId(
            network.getNodes()[currentNetNodeId].x,
            network.getNodes()[currentNetNodeId].y
        );

        uint32_t nextNetNodeId = line.route[nextIndex];
        uint32_t nextRegionId = agg.getRegionId(
            network.getNodes()[nextNetNodeId].x,
            network.getNodes()[nextNetNodeId].y
        );

        uint32_t prevNetNodeId = line.route[prevIndex];
        uint32_t prevRegionId = agg.getRegionId(
            network.getNodes()[prevNetNodeId].x,
            network.getNodes()[prevNetNodeId].y
        );

        // СОЗДАНИЕ ОСТАНОВОК
        std::unordered_map<uint32_t, TransportStop> mockTransportStops = createStops(agg, network);

        // СОЗДАНИЕ ТРАНСПОРТА (едет в депо от узла 1 к узлу 2, направление true)
        std::shared_ptr<Transport> transport = std::make_shared<Transport>();
        transport->setLineId(0);
        transport->setExitFromDepo(360);
        transport->setEntranceToDepo(1200);
        transport->setCapacity(50);
        transport->setCurrentIndexOfLine(currentIndex);
        transport->setDirection(true);
        transport->setState(TransportState::RETURNING_TO_DEPO);
        transport->setTransportType(line.type);
        transport->setCurrentRegion(currentRegionId);

        auto& stop = mockTransportStops.at(currentRegionId);

        // 1. СОЗДАНИЕ 5 ПОПУТНЫХ АГЕНТОВ (направление true, едут в узел 2)
        TransportPath pathTrue;
        pathTrue.nodes = {currentRegionId, nextRegionId};
        pathTrue.lineIds = {0};
        pathTrue.directions = {true};

        std::vector<std::shared_ptr<Human>> humansTrue;
        for (int j = 0; j < 5; j++) {
            std::shared_ptr<Human> human = std::make_shared<Human>();
            human->setPath(pathTrue);
            human->setCurrentIndexOfPath(0);
            human->setState(HumanState::WAIT_FOR_TRANSPORT);

            humansTrue.push_back(human);
            stop.addPassenger(human, line.type);
        }

        // 2. СОЗДАНИЕ 5 ВСТРЕЧНЫХ АГЕНТОВ (направление false, едут в узел 0)
        TransportPath pathFalse;
        pathFalse.nodes = {currentRegionId, prevRegionId};
        pathFalse.lineIds = {0};
        pathFalse.directions = {false};

        std::vector<std::shared_ptr<Human>> humansFalse;
        for (int j = 0; j < 5; j++) {
            std::shared_ptr<Human> human = std::make_shared<Human>();
            human->setPath(pathFalse);
            human->setCurrentIndexOfPath(0);
            human->setState(HumanState::WAIT_FOR_TRANSPORT);

            humansFalse.push_back(human);
            stop.addPassenger(human, line.type);
        }

        MinHeap mockMinHeap;
        AgglomerationContext context(agg, network, mockMinHeap, mockTransportStops);
        context.time = time;

        // ВЫПОЛНЕНИЕ ШАГА
        transport->step(context);

        // ПРОВЕРКА РЕЗУЛЬТАТОВ
        assertTest(uint32_t(TransportState::RETURNING_TO_DEPO), uint32_t(transport->getState()),
                   test.message + " [Состояние транспорта должно остаться RETURNING_TO_DEPO]");

        assertTest(uint32_t(5), transport->getPassengersCount(),
                   test.message + " [Транспорт должен забрать только 5 попутных пассажиров]");

        assertTest(uint32_t(5), stop.getPassengersCount(line.type),
                   test.message + " [На остановке должны остаться 5 встречных пассажиров]");

        assertTest(nextIndex, transport->getCurrentIndexOfLine(),
                   test.message + " [Транспорт должен продвинуться к индексу 2]");

        for (const auto& pass : humansTrue) {
            assertTest(uint32_t(HumanState::IN_TRANSPORT), uint32_t(pass->getState()),
                       test.message + " [Состояние попутного пассажира должно стать IN_TRANSPORT]");
        }

        for (const auto& pass : humansFalse) {
            assertTest(uint32_t(HumanState::WAIT_FOR_TRANSPORT), uint32_t(pass->getState()),
                       test.message + " [Состояние встречного пассажира должно остаться WAIT_FOR_TRANSPORT]");
        }
    });
}

void AgentsTests::partialPassengerDischargingAtStation() {
    std::vector<TestResult> results {
         {true, "Проверка на корректность высадки"}
     };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(results, [](int i, const TestResult& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/transportStepInteractionTest/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/transportStepInteractionTest/network.txt";
        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);
        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        // ПЕРЕМЕННЫЕ ОКРУЖЕНИЯ
        uint32_t time = 600;

        // СОЗДАНИЕ ОСТАНОВОК
        std::unordered_map<uint32_t, TransportStop> mockTransportStops = createStops(agg, network);

        // СОЗДАНИЕ ТРАНСПОРТА
        std::shared_ptr<Transport> transport = std::make_shared<Transport>();
        transport->setLineId(0);
        transport->setExitFromDepo(100);
        transport->setEntranceToDepo(1000);
        transport->setCapacity(50);
        transport->setCurrentIndexOfLine(2);
        transport->setDirection(true);
        transport->setState(TransportState::ON_ROUTE);
        transport->setTransportType(TransportType::Train);
        transport->setCurrentRegion(2);

        // СОЗДАНИЕ АГЕНТОВ

        TransportPath universalPathTrue;
        universalPathTrue.nodes = {0, 2};
        universalPathTrue.lineIds = {0};
        universalPathTrue.directions = {true};

        std::vector<std::shared_ptr<Human>> humansExit;
        for (int i = 0; i < 5; i++) {
            std::shared_ptr<Human> human = std::make_shared<Human>();
            human->setPath(universalPathTrue);
            human->setCurrentIndexOfPath(0);
            human->setState(HumanState::IN_TRANSPORT);

            humansExit.push_back(human);
            transport->addPassenger(human);
        }

        //
        TransportPath universalPathFalse;
        universalPathFalse.nodes = {0, 3};
        universalPathFalse.lineIds = {0};
        universalPathFalse.directions = {true};

        std::vector<std::shared_ptr<Human>> humansNotExit;
        for (int i = 0; i < 5; i++) {
          std::shared_ptr<Human> human = std::make_shared<Human>();
          human->setPath(universalPathFalse);
          human->setCurrentIndexOfPath(0);
          human->setState(HumanState::IN_TRANSPORT);

          humansNotExit.push_back(human);
          transport->addPassenger(human);
      }

        MinHeap mockMinHeap;
        AgglomerationContext context(agg, network, mockMinHeap, mockTransportStops);
        context.time = time;

        transport->step(context);

        assertTest(uint32_t(5), transport->getPassengersCount(),
                    test.message + " [Проверка числа пассажиров в транспорте]");

        // ПРОВЕРКА СОСТОЯНИЙ ЛЮДЕЙ - ДОЛЖНЫ БЫТЬ ПЕШИЕ И НАХОДИТСЯ В НОДЕ ОСТАНОВКИ
        for (auto pass : humansExit) {
            assertTest(uint32_t(HumanState::WALK), uint32_t(pass->getState()),
            test.message + " [Проверка состояния пассажира]");

            assertTest(uint32_t(2), pass->getCurrentRegion(),
            test.message + " [Проверка узла пассажира]");
        }

        for (auto pass : humansNotExit) {
            assertTest(uint32_t(HumanState::IN_TRANSPORT), uint32_t(pass->getState()),
            test.message + " [Проверка состояния пассажира]");

            assertTest(uint32_t(0), pass->getCurrentRegion(),
            test.message + " [Проверка узла пассажира]");

        }

     });
}
void AgentsTests::passengerDischargingAtTerminalStation() {
    std::vector<TestResult> results {
        {true, "Высадка 5 пассажиров на крайней станции и разворот транспорта"}
    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(results, [](int i, const TestResult& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/transportStepInteractionTest/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/transportStepInteractionTest/network.txt";
        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);
        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        // ПЕРЕМЕННЫЕ ОКРУЖЕНИЯ
        uint32_t time = 600;
        const auto& line = network.getLines()[0];

        uint32_t prevIndex = 2;     // Откуда приехал транспорт (id: 2)
        uint32_t terminalIndex = 3; // Крайняя станция линии (id: 3)

        uint32_t prevNetNodeId = line.route[prevIndex];
        uint32_t prevRegionId = agg.getRegionId(
            network.getNodes()[prevNetNodeId].x,
            network.getNodes()[prevNetNodeId].y
        );

        uint32_t terminalNetNodeId = line.route[terminalIndex];
        uint32_t terminalRegionId = agg.getRegionId(
            network.getNodes()[terminalNetNodeId].x,
            network.getNodes()[terminalNetNodeId].y
        );

        // СОЗДАНИЕ ОСТАНОВОК
        std::unordered_map<uint32_t, TransportStop> mockTransportStops = createStops(agg, network);

        // СОЗДАНИЕ ТРАНСПОРТА (прибыл на крайнюю станцию index = 3 в направлении true)
        std::shared_ptr<Transport> transport = std::make_shared<Transport>();
        transport->setLineId(0);
        transport->setExitFromDepo(100);
        transport->setEntranceToDepo(1000);
        transport->setCapacity(50);
        transport->setCurrentIndexOfLine(terminalIndex);
        transport->setDirection(true);
        transport->setState(TransportState::ON_ROUTE);
        transport->setTransportType(line.type);
        transport->setCurrentRegion(terminalRegionId);

        // СОЗДАНИЕ 5 ПАССАЖИРОВ В САЛОНЕ (едут до крайней станции terminalRegionId)
        TransportPath universalPath;
        universalPath.nodes = {prevRegionId, terminalRegionId};
        universalPath.lineIds = {0};
        universalPath.directions = {true};

        std::vector<std::shared_ptr<Human>> humans;
        for (int j = 0; j < 5; j++) {
            std::shared_ptr<Human> human = std::make_shared<Human>();
            human->setPath(universalPath);
            human->setCurrentIndexOfPath(0);
            human->setState(HumanState::IN_TRANSPORT);

            humans.push_back(human);
            transport->addPassenger(human);
        }

        MinHeap mockMinHeap;

        AgglomerationContext context(agg, network, mockMinHeap, mockTransportStops);
        context.time = time;

        // ВЫПОЛНЕНИЕ ШАГА
        transport->step(context);

        // ПРОВЕРКА РЕЗУЛЬТАТОВ
        assertTest(uint32_t(0), transport->getPassengersCount(),
                   test.message + " [В транспорте должно остаться 0 пассажиров]");

        assertTest(size_t(5), mockMinHeap.size(),
                   test.message + " [Все 5 высаженных пассажиров должны вернуться в кучу]");

        assertTest(false, transport->getDirection(),
                   test.message + " [Направление транспорта должно измениться на обратное (false)]");

        assertTest(prevIndex, transport->getCurrentIndexOfLine(),
                   test.message + " [Транспорт должен направиться к предыдущей станции (index 2)]");

        for (const auto& pass : humans) {
            assertTest(uint32_t(HumanState::WALK), uint32_t(pass->getState()),
                       test.message + " [Состояние высаженного пассажира должно стать WALK]");

            assertTest(terminalRegionId, pass->getCurrentRegion(),
                       test.message + " [Текущий регион пассажира должен обновиться на крайнюю станцию]");
        }
    });
}
// void AgentsTests::dischargingWhileReturningToDepoNotAtDepoStation() {}
// void AgentsTests::dischargingAtDepoStationWhileReturningToDepo() {}

void AgentsTests::simultaneousPassengerBoardingAndDischarging() {
    std::vector<TestResult> results {
        {true, "Одновременная высадка, проезд транзитных и выборочная посадка на станции"}
    };

    std::cout << BOLD_MAGENTA << __FUNCTION__ << RESET << std::endl;
    runTests(results, [](int i, const TestResult& test) {
        auto aggDataDirection = std::string(DATA_DIRECTION) + "/transportStepInteractionTest/agg.txt";
        auto netDataDirection = std::string(DATA_DIRECTION) + "/transportStepInteractionTest/network.txt";
        std::ifstream fin_agg(aggDataDirection);
        std::ifstream fin_net(netDataDirection);
        Agglomeration agg(fin_agg);
        TransportNetwork network(fin_net);

        // ПЕРЕМЕННЫЕ ОКРУЖЕНИЯ
        uint32_t time = 600;
        const auto& line = network.getLines()[0];

        uint32_t prevIndex = 0;    // Откуда приехал транспорт (id: 0)
        uint32_t currentIndex = 1; // Текущая станция обмена (id: 1)
        uint32_t nextIndex = 2;    // Следующая станция (id: 2)
        uint32_t endIndex = 3;     // Конечная станция (id: 3)

        uint32_t prevRegionId = agg.getRegionId(
            network.getNodes()[line.route[prevIndex]].x,
            network.getNodes()[line.route[prevIndex]].y
        );
        uint32_t currentRegionId = agg.getRegionId(
            network.getNodes()[line.route[currentIndex]].x,
            network.getNodes()[line.route[currentIndex]].y
        );
        uint32_t nextRegionId = agg.getRegionId(
            network.getNodes()[line.route[nextIndex]].x,
            network.getNodes()[line.route[nextIndex]].y
        );
        uint32_t endRegionId = agg.getRegionId(
            network.getNodes()[line.route[endIndex]].x,
            network.getNodes()[line.route[endIndex]].y
        );

        // СОЗДАНИЕ ОСТАНОВОК
        std::unordered_map<uint32_t, TransportStop> mockTransportStops = createStops(agg, network);

        // СОЗДАНИЕ ТРАНСПОРТА (вместимость 10, чтобы проверить, что высадка освобождает места до посадки)
        std::shared_ptr<Transport> transport = std::make_shared<Transport>();
        transport->setLineId(0);
        transport->setExitFromDepo(100);
        transport->setEntranceToDepo(1000);
        transport->setCapacity(10);
        transport->setCurrentIndexOfLine(currentIndex);
        transport->setDirection(true);
        transport->setState(TransportState::ON_ROUTE);
        transport->setTransportType(line.type);
        transport->setCurrentRegion(currentRegionId);

        // 1. В ТРАНСПОРТЕ: 5 человек ВЫСАЖИВАЮТСЯ на текущей станции (едут 0 -> 1)
        TransportPath pathDischarging;
        pathDischarging.nodes = {prevRegionId, currentRegionId};
        pathDischarging.lineIds = {0};
        pathDischarging.directions = {true};

        std::vector<std::shared_ptr<Human>> humansDischarging;
        for (int j = 0; j < 5; j++) {
            auto human = std::make_shared<Human>();
            human->setPath(pathDischarging);
            human->setCurrentIndexOfPath(0);
            human->setState(HumanState::IN_TRANSPORT);

            humansDischarging.push_back(human);
            transport->addPassenger(human);
        }

        // 2. В ТРАНСПОРТЕ: 5 человек ЕДУТ ДАЛЬШЕ (едут 0 -> 3)
        TransportPath pathTransit;
        pathTransit.nodes = {prevRegionId, endRegionId};
        pathTransit.lineIds = {0};
        pathTransit.directions = {true};

        std::vector<std::shared_ptr<Human>> humansTransit;
        for (int j = 0; j < 5; j++) {
            auto human = std::make_shared<Human>();
            human->setPath(pathTransit);
            human->setCurrentIndexOfPath(0);
            human->setState(HumanState::IN_TRANSPORT);

            humansTransit.push_back(human);
            transport->addPassenger(human);
        }

        auto& stop = mockTransportStops.at(currentRegionId);

        // 3. НА ОСТАНОВКЕ: 5 человек САДЯТСЯ в транспорт (едут 1 -> 2, направление true)
        TransportPath pathBoardingTrue;
        pathBoardingTrue.nodes = {currentRegionId, nextRegionId};
        pathBoardingTrue.lineIds = {0};
        pathBoardingTrue.directions = {true};

        std::vector<std::shared_ptr<Human>> humansBoardingTrue;
        for (int j = 0; j < 5; j++) {
            auto human = std::make_shared<Human>();
            human->setPath(pathBoardingTrue);
            human->setCurrentIndexOfPath(0);
            human->setState(HumanState::WAIT_FOR_TRANSPORT);

            humansBoardingTrue.push_back(human);
            stop.addPassenger(human, line.type);
        }

        // 4. НА ОСТАНОВКЕ: 5 человек НЕ ПОДХОДИТ этот транспорт (едут 1 -> 0, направление false)
        TransportPath pathBoardingFalse;
        pathBoardingFalse.nodes = {currentRegionId, prevRegionId};
        pathBoardingFalse.lineIds = {0};
        pathBoardingFalse.directions = {false};

        std::vector<std::shared_ptr<Human>> humansBoardingFalse;
        for (int j = 0; j < 5; j++) {
            auto human = std::make_shared<Human>();
            human->setPath(pathBoardingFalse);
            human->setCurrentIndexOfPath(0);
            human->setState(HumanState::WAIT_FOR_TRANSPORT);

            humansBoardingFalse.push_back(human);
            stop.addPassenger(human, line.type);
        }

        MinHeap mockMinHeap;
        AgglomerationContext context(agg, network, mockMinHeap, mockTransportStops);
        context.time = time;

        // ВЫПОЛНЕНИЕ ШАГА
        transport->step(context);

        // ПРОВЕРКА РЕЗУЛЬТАТОВ
        assertTest(uint32_t(10), transport->getPassengersCount(),
                   test.message + " [В салоне должно быть 10 человек (5 транзитных + 5 новых)]");

        assertTest(size_t(5), mockMinHeap.size(),
                   test.message + " [В кучу должны вернуться 5 высаженных пассажиров]");

        assertTest(uint32_t(5), stop.getPassengersCount(line.type),
                   test.message + " [На остановке должны остаться 5 неподходящих пассажиров]");

        // Проверка высаженных
        for (const auto& pass : humansDischarging) {
            assertTest(uint32_t(HumanState::WALK), uint32_t(pass->getState()),
                       test.message + " [Высаженный пассажир должен перейти в WALK]");
            assertTest(currentRegionId, pass->getCurrentRegion(),
                       test.message + " [Регион высаженного должен обновиться на текущий]");
        }

        // Проверка транзитных
        for (const auto& pass : humansTransit) {
            assertTest(uint32_t(HumanState::IN_TRANSPORT), uint32_t(pass->getState()),
                       test.message + " [Транзитный пассажир должен остаться IN_TRANSPORT]");
        }

        // Проверка севших
        for (const auto& pass : humansBoardingTrue) {
            assertTest(uint32_t(HumanState::IN_TRANSPORT), uint32_t(pass->getState()),
                       test.message + " [Попутный пассажир должен перейти в IN_TRANSPORT]");
        }

        // Проверка оставшихся на остановке
        for (const auto& pass : humansBoardingFalse) {
            assertTest(uint32_t(HumanState::WAIT_FOR_TRANSPORT), uint32_t(pass->getState()),
                       test.message + " [Неподходящий пассажир должен остаться WAIT_FOR_TRANSPORT]");
        }
    });
}


void AgentsTests::runHumanTests() {
    humanIsItNextNodeTest();
    humanIsItSuitableTransport();
    humanStepTest();
}


void AgentsTests::transportAtomicStepTests() {
    // Посадка
    passengerBoardingAlongTheCenterOfTheLine();
    arrivalAtAnEmptyStation();
    arrivalAtTerminalStation();
    departureFromDepoAtTerminalStation();
    boardingWhileReturningToDepoNotAtDepoStation();

    // Высадка
    partialPassengerDischargingAtStation();
    passengerDischargingAtTerminalStation();

    // Совмещение
    simultaneousPassengerBoardingAndDischarging();
}

void AgentsTests::runTransportTests() {
    transportAddPassengerTest();
    transportRemovePassengerTest();
    transportDischargePassengersAtNodeTest();
    transportStepMovementTest();

    transportAtomicStepTests();
}


void AgentsTests::RunAllTests() {
    runHumanTests();
    runTransportTests();
}