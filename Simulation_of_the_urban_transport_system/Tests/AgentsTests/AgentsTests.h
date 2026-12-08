//
// Created by mac on 09.11.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_AGENTSTESTS_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_AGENTSTESTS_H
#include <cstdint>
#include "../Tests.h"
#include "Data/Agent/Agent.h"
#include "Data/Agent/TransportPath/TransportPath.h"



class AgentsTests {
    public:

    ///
    /// ТЕСТИРОВАНИЯ КЛАСТЕРА ОБЪЕКТОВ @class BaseAgent
    static void RunAllTests();
    ///

    ///
    /// ТЕСТИРОВАНИЕ КЛАССА @class Human
    static void runHumanTests();
    ///

    /**
     *  Интеграционный тест
     *  Проверка метода @def Human::isItNextNode
     */
    struct HumanIsItNextNodeTestData : TestResult{
        TransportPath path;
        uint32_t currentIndexOfPath;

        uint32_t interestingNode;
        bool result;
    };
    static void humanIsItNextNodeTest();

    /**
     *  Интеграционный тест
     *  Проверка метода @def Human::isItSuitableTransport
     */
    struct HumanIsItSuitableTransportData : TestResult {
        TransportPath path;
        uint32_t currentIndexOfPath;

        int32_t interestingLineId;
        bool interestingDirection;

        bool result;
    };
    static void humanIsItSuitableTransport();

    /**
     *  Интеграционный тест
     *  Проверка метода @def Human::step
     */
    struct HumanStepTestData : TestOnData {
        TransportPath path;
        uint32_t currentIndexOfPath;
        HumanState state;
        std::vector<Human::PathAnchor> anchors;

        HumanState expectedState;
        bool expectedFuncValue;
    };
    static void humanStepTest();



    ///
    /// ТЕСТИРОВАНИЕ КЛАССА @class Transport
    static void runTransportTests();
    ///

    /**
     *  Интеграционный тест
     *  Проверка метода @def @def Transport::addPassenger
     */
    struct TransportAddPassengerTestData : TestOnData {
        // Начальное состояние транспорта
        TransportType transportType;
        uint32_t capacity;
        uint32_t initialPassengerCount; // Сколько пассажиров уже сидит внутри

        // Данные пассажира, которого пытаемся посадить
        HumanState passengerState;

        // Ожидаемые результаты
        bool expectedAddResult;
        size_t expectedFinalCount;
    };
    static void transportAddPassengerTest();

    /**
     *  Интеграционный тест
     *  Проверка метода @def Transport::removePassenger
     */
    struct TransportRemovePassengerTestData : TestOnData {
        // Данные для наполнения автобуса
        uint32_t passengersCount; // Идентификаторы людей в салоне

        bool removedAgent;        // Флаг - будет ли удален агент

        // Ожидаемые результаты
        bool expectedFound;             // Ожидаем ли мы, что метод найдет агента (не nullptr)
        size_t expectedFinalCount;      // Сколько людей должно остаться в салоне
    };
    static void transportRemovePassengerTest();

    /**
     *  Интеграционный тест
     *  Проверка метода @def Transport::dischargePassengersAtNode
     */
    struct TransportDischargePassengersAtNodeTestData : TestOnData {
        uint32_t currentNodeId;             // На какой узел приехал транспорт

        // Описание пассажиров, которых мы сажаем на старте
        struct PassengerMockData {
            std::vector<uint32_t> nodes;    // Маршрут узлов (nodes[1] будет целевым для высадки)
            uint32_t currentIndexOfPath;
        };
        std::vector<PassengerMockData> initialPassengers;

        // Ожидаемые результаты
        size_t expectedDischargedCount;     // Сколько людей должно выйти
        size_t expectedRemainingCount;      // Сколько людей должно остаться в салоне
    };
    static void transportDischargePassengersAtNodeTest();

    /**
     *  Интеграционный тест
     *  Проверка метода @def Transport::step (изоляция движения)
     */
    struct TransportStepMovementTestData : TestOnData {
        uint32_t simulatedTime;             // Виртуальное время context.time

        // Начальные параметры транспорта
        uint32_t lineId;
        TransportType transportType;
        TransportState initialState;
        uint32_t currentIndexOfLine;
        uint32_t exitFromDepo;
        uint32_t entranceToDepo;
        bool direction;


        // Ожидаемые результаты ПОСЛЕ вызова step()
        TransportState expectedState;
        uint32_t expectedIndex;
        bool expectedDirection;
    };
    static void transportStepMovementTest();


    ///
    /// ЗАПУСК АТОМАРНЫХ МЕТОДОВ ТЕСТИРОВАНИЯ ШАГА ТРАНСПОРТА
    static void transportAtomicStepTests();
    ///

    /// ПОСАДКИ ПАССАЖИРОВ
    /**
     *  Атомарный тест
     *  @def Transport::step
     *  Посадка пассажиров по центру линии:
     *  Т приехал не на крайнюю станцию, на станции стоят 5 Ч
     *  намеренные ехать в направлении движения Т и 5 в обратном направлении
    */
    static void passengerBoardingAlongTheCenterOfTheLine();

    /**
     *  Атомарный тест
     *  @def Transport::step
     *  приезд на пустую станцию:
     *  Т приезжает на пустую станцию
    */
    static void arrivalAtAnEmptyStation();

    /**
    *  Атомарный тест
    *  @def Transport::step
    *  Приезд на крайнюю станцию:
    *  Т приезжает на крайнюю станцию, 5 Ч едут в единственном направлении
   */
    static void arrivalAtTerminalStation();

    /**
     *  Атомарный тест
     *  @def Transport::step
     *  Выезд из депо:
     *  Т выезжает из депо крайней станции, 5 Ч ждут его
    */
    static void departureFromDepoAtTerminalStation();

    /**
     *  Атомарный тест
     *  @def Transport::step
     *  Посадка при следовании в депо (промежуточная станция):
     *  Т находится в состоянии «отправляется в депо», проводит посадку примера .1. не на станции депо
    */
    static void boardingWhileReturningToDepoNotAtDepoStation();

    // /**
    //  *  Атомарный тест
    //  *  @def Transport::step
    //  *  Прибытие на конечную станцию депо:
    //  *  Т в состоянии «отправляется в депо» приезжает на станцию депо, для 5 Ч подходит направление этого Т
    // */
    // static void arrivalAtDepoStationWhileReturningToDepo();


    /// ВЫСАДКИ ПАССАЖИРОВ
    /**
     *  Атомарный тест
     *  @def Transport::step
     *  Частичная высадка пассажиров на станции:
     *  В Т 5 Ч выходят на станции ещё 5 едут дальше
    */
    static void partialPassengerDischargingAtStation();

    /**
     *  Атомарный тест
     *  @def Transport::step
     *  Высадка на крайней станции:
     *  5 Ч едут в Т до крайней станции, следующая остановка Т - крайняя станция
    */
    static void passengerDischargingAtTerminalStation();

    // /**
    //  *  Атомарный тест
    //  *  @def Transport::step
    //  *  Высадка при следовании в депо (промежуточная станция):
    //  *  Т находится в состоянии «отправляется в депо» и высаживает людей не на станции депо
    // */
    // static void dischargingWhileReturningToDepoNotAtDepoStation();

    // /**
    //  *  Атомарный тест
    //  *  @def Transport::step
    //  *  Прибытие на станцию депо с пассажирами:
    //  *  Т находится в состоянии «отправляется в депо», 5 Ч едут в нём
    // */
    // static void dischargingAtDepoStationWhileReturningToDepo();

    /// СОВМЕЩЕНИЕ
    /**
     *  Атомарный тест
     *  @def Transport::step
     *  Одновременная посадка и высадка:
     *  в Т: 5 Ч высаживаются на станции, 5 Ч едут дальше
     *  на Stop: 5 Ч садятся в Т, 5 этот Т не подходит
    */
    static void simultaneousPassengerBoardingAndDischarging();






    // /**
    //  *  Атомарный тест
    //  *  @def Transport::step
    //  *  Проверка на корректность высадки:
    //  *  Автобус пустой, на остановке стоят подходящие люди
    //  *  (совпадают lineId и direction). Проверяем, что они перешли
    //  *  в салон и исчезли с остановки.
    // */
    // static void testBoardingSuccess();
    // /**
    //  *  Атомарный тест
    //  *  @def Transport::step
    //  *  Проверка на корректность посадки людей:
    //  *  На остановке стоят «чужие» люди
    //  *  (ждут другую линию или встречный автобус).
    //  *  Проверяем, что автобус их не тронул.
    // */
    // static void testBoardingFiltering();
    // /**
    //  *  Атомарный тест
    //  *  @def Transport::step
    //  *  Проверка на нехватку места в транспорте:
    //  *  Мест в автобусе меньше, чем людей в очереди.
    //  *  Проверяем, что сели только первые (FIFO),
    //  *  а остальные остались на остановке.
    // */
    // static void testBoardingCapacityLimit();
    // /**
    //  *  Атомарный тест
    //  *  @def Transport::step
    //  *  Проверка на нехватку места в транспорте:
    //  *  Автобус везет транзитных и выходящих пассажиров.
    //  *  Проверяем, что нужные вышли, вернулись в MinHeap с правильным временем
    //  *  и сдвинули свой currentIndexOfPath, а транзитные поехали дальше.
    // */
    // static void testDischargingSuccess();
    // /**
    //  *  Атомарный тест
    //  *  @def Transport::step
    //  *  Проверка одновременную высадку и посадку:
    //  *  Автобус забит под завязку (capacity = 2), но на остановке 1 человек выходит.
    //  *  Проверяем порядок фаз: сначала должна произойти высадка (освободится 1 место),
    //  *  и только потом посадка 1 нового человека с остановки.
    // */
    // static void testExchangeAtStop();





    /**
       * @brief Универсальный метод проверки утверждений (Assertion)
       * @tparam T Тип сравниваемых значений (должен поддерживать оператор == и вывод в поток <<)
       * @param expected Ожидаемое (эталонное) значение
       * @param actual Фактически полученное в коде значение
       * @param testDescription Описание проверяемого шага теста
       */
    template <typename T>
    static void assertTest(const T& expected, const T& actual, const std::string& testDescription) {
        // Константы для красивого цветного вывода в терминал (у вас в коде уже есть RESET, BOLD_YELLOW и т.д.)
        const std::string GREEN = "\033[32m";
        const std::string RED   = "\033[31m";
        const std::string RESET = "\033[0m";

        if (expected == actual) {
            std::cout << GREEN << "  [OK] " << RESET << testDescription << std::endl;
        } else {
            std::cout << RED << "  [FAIL] " << RESET << testDescription << std::endl;
            std::cout << RED << "         Ожидалось: " << expected << std::endl;
            std::cout << "         Получено:  " << actual << RESET << std::endl;

            throw std::runtime_error(testDescription);
        }
    }
};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_AGENTSTESTS_H
