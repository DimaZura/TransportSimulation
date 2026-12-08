//
// Created by mac on 18.09.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_AGENT_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_AGENT_H
#include <utility>
#include <vector>

#include "global.h"
#include "TransportPath/TransportPath.h"
#include <memory>

#include "Data/Logs/ModelData/ModelData.h"
#include "Data/Transport/TransportLine/TransportLine.h"

class AgglomerationContext;

enum class RequestType {
    WALK_TO_NODE,
    WAIT_FOR_TRANSPORT,
    PUT_IN_TRANSPORT,
    IDLE,
};

struct MoveRequest {
    RequestType type;

    uint32_t agentId;
    uint32_t toNodeId;

    TransportType transportType;
};


class IAgent {
public:

    virtual ~IAgent() = default;

    // Метод для получения намерения этого агента
    // - MoveRequest хранит намерение на следующий шаг этого агента
    // {данный параметр попадает в Engine и проверяется на достижимость}
    virtual MoveRequest move(AgglomerationContext& context) = 0;

    // Метод вызываемый при удовлетворительном ответе Engine на MoveRequest полученного из move
    // Производит переключение состояния агента на состояние следующего шага
    virtual bool step(AgglomerationContext& context) = 0;

    // Метод отображения
    virtual void show() = 0;

    // Метод для сохранения логов агента
    virtual void saveLogs(ModelData& data, AgglomerationContext& context) = 0;
};


class BaseAgent : public IAgent, public std::enable_shared_from_this<BaseAgent> {
public:

    BaseAgent(uint32_t inCurrentRegion) : id(generateNextId()), currentRegion(inCurrentRegion) {};
    BaseAgent() : id(generateNextId()) {};
    ~BaseAgent() override = default;

    // Описан в IAgent
    MoveRequest move(AgglomerationContext& context) override {return MoveRequest();};
    // Описан в IAgent
    bool step(AgglomerationContext& context) override {waitFor = 1440;return true;};

    void show() override ;

    void saveLogs(ModelData& data, AgglomerationContext& context) override;

    // получить индекс
    [[nodiscard]] uint32_t getId() const {return id;};
    // получить индекс текущего региона
    [[nodiscard]] uint32_t getCurrentRegion() const {return currentRegion;};

    [[nodiscard]] uint32_t getWaitFor() const { return waitFor; }

    void setCurrentRegion(uint32_t inCurrentRegion) {currentRegion = inCurrentRegion;}
    // Безопасный сеттер (вызывать только когда агента НЕТ в куче!)
    void setWaitFor(uint32_t time) { waitFor = time; }
protected:

    static uint32_t generateNextId();

    uint32_t id;
    uint32_t currentRegion = 0;
    // Время (мин. от начала суток) следующего взаимодействия
    uint32_t waitFor = 0;
};

enum class HumanState {
    HOME,               // Находится дома
    WORK,               // Находится на работе
    IN_TRANSPORT,       // Нвходится в транспотре
    WAIT_FOR_TRANSPORT, // Ожидает прибытие транспорта
    WALK                // Перемещается без транспорта
};
class Human : public BaseAgent {
public:

    /**
     * @struct PathAnchor
     * @brief Якорная точка пути, на которой агент
     * задерживается на определенное время.
     *
     * @var PathAnchor::nodeIndex
     * Указывает на каком узле стоит якорь.
     *
     * @var PathAnchor::tima
     * Указывает до какого времени агент прибывает в якорной точке.
     *
     * @var PathAnchor::state
     * Указывает в какое состояние перейдет агент в этой точке.
     */
    struct PathAnchor {
        uint32_t regionId;  // Индекс региона
        uint32_t time;       // Время в минутах от начала суток
        HumanState state;    // Состояние агент в этой точке
    };


    Human() = default;
    Human(uint32_t inCurrentRegion) : BaseAgent(inCurrentRegion) {};
    ~Human() override = default;

    /// МЕТОДЫ ИНТЕРФЕЙСА

    // Описан в IAgent
    MoveRequest move(AgglomerationContext& context) override;
    // Описан в IAgent
    bool step(AgglomerationContext& context) override;
    // Отображение
    void show() override;
    // сохранение логов
    void saveLogs(ModelData& data, AgglomerationContext& context) override;

    /// ВСПОМОГАТЕЛЬНЫЕ МЕТОДЫ ПРОВЕРКИ

    // Проверка на то является ли эта вершина следующей
    bool isItNextNode(uint32_t nodeId);
    // Проверяем подходит ли человеку этот транспорт
    bool isItSuitableTransport(int32_t lineId, bool direction);

    /// МЕТОДЫ ИЗМЕНЕНИЯ

    // Совершает шаг агентом
    void incrementIndexOfPath();
    // добавить якорную точку
    void addPathAnchor(uint32_t inNodeId, uint32_t inTime, HumanState setState);
    // вспомогательный метод для завершения пути в обратную сторону к дому
    void complementTheReturnHome();

    // установить путь
    void setPath(TransportPath inPath) {path = inPath;};
    // Установка состояния
    void setState(HumanState inState) {state = inState;};
    // Установить текущий индекс массива пути
    void setCurrentIndexOfPath(uint32_t inIndex) {currentIndexOfPath = inIndex;}

    /// МЕТОДЫ ПОЛУЧЕНИЯ ДАННЫХ

    // получить путь
    TransportPath& getPath() {return path;};
    // получить состояние
    HumanState getState() {return state;};
private:

    /// РЕАЛИЗАЦИЯ МЕТОДОВ ПЕРЕХОДА КОНЕЧНОГО АВТОМАТА СОСТОЯНИЙ

    // МЕТОДЫ ХЕЛПЕРЫ ДЛЯ ФУНКЦИЙ ПЕРЕХОДА

    // попытка использования путевого якоря
    bool tryPathAnchor();
    // проверка на завершение пути
    [[nodiscard]] bool isPathFinished();
    // получить тип предстоящего сегмента
    [[nodiscard]] TransportType getCurrentSegmentTransportType(AgglomerationContext& context);

    // обработчики перевод в состояние
    bool toHomeState(AgglomerationContext& context);
    bool toWorkState(AgglomerationContext& context);
    bool toWalkState(AgglomerationContext& context);
    bool toWaitForTransportState(AgglomerationContext& context, uint32_t stopNodeId, TransportType segmentType);
    /** Переход в состояние IN_TRANSPORT
     * не контролирует агент человека
     */

    // обработчики перевод из состояния
    bool fromHomeState(AgglomerationContext& context);
    bool fromWorkState(AgglomerationContext& context);
    bool fromWalkState(AgglomerationContext& context);
    /** Переход из состояний IN_TRANSPORT и WAIT_FOR_TRANSPORT
      * не контролирует агент человека
      */


    HumanState state = HumanState::HOME;
    // Якорные точки
    std::vector<PathAnchor> pathAnchors;
    /// В методе step я буду проверять, не является ли pathAnchors[nexAnchorIndex].nodeIndex текущем нодом пути
    /// если является то буду
    // Следующая якорная точка
    uint32_t nexAnchorIndex = 0;
    /// Поле устанавливается как pathAnchors[nexAnchor].time - то есть время в которое агент
    /// возобновит движение
    // Путь
    TransportPath path;
    // Индекс текущего шага пути
    uint32_t currentIndexOfPath = 0;
};

enum class TransportState { IN_DEPO, ON_ROUTE, RETURNING_TO_DEPO };

class Transport : public BaseAgent {
public:

    Transport() = default;
    Transport(TransportType type);
    Transport(uint32_t inLineId, TransportType type);

    ~Transport() override = default;

    /// МЕТОДЫ ИНТЕРФЕЙСА

    MoveRequest move(AgglomerationContext& context) override;
    bool step(AgglomerationContext& context) override;
    void show() override;
    void saveLogs(ModelData& data, AgglomerationContext& context) override;

    /// МЕТОДЫ ИЗМЕНЕНИЯ

    void setLineId(uint32_t inLineId) {lineId = inLineId;};
    void setExitFromDepo(uint32_t inExitFromDepo) {exitFromDepo = inExitFromDepo;};
    void setEntranceToDepo(uint32_t inEntranceToDepo) {entranceToDepo = inEntranceToDepo;};
    void setCapacity(uint32_t inCapacity) {capacity = inCapacity;}
    void setCurrentIndexOfLine(uint32_t inCurrentIndex) {currentIndexOfLine = inCurrentIndex;}
    void setState(TransportState inState) {state = inState;}
    void setDirection(bool inDirection) {direction = inDirection;};
    void setTransportType(TransportType inType) {transportType = inType;};

    // Управление пассажирами

    bool addPassenger(const std::shared_ptr<Human>& passenger);

    std::shared_ptr<Human> removePassenger(uint32_t passengerId);
    std::vector<std::shared_ptr<Human>> dischargePassengersAtNode(uint32_t currentNodeId);

    /// МЕТОДЫ ПОЛУЧЕНИЯ ДАННЫХ

    [[nodiscard]] uint32_t getCapacity() const {return capacity;};
    [[nodiscard]] uint32_t getPassengersCount() const {return passengers.size();};
    [[nodiscard]] uint32_t getSpeed() const {return speed;};
    [[nodiscard]] uint32_t getLineId() const {return lineId;}
    TransportState getState() {return state;};
    TransportType getTransportType() {return transportType;};
    uint32_t getCurrentIndexOfLine() {return currentIndexOfLine;};
    bool getDirection() {return direction;};


protected:
    // IN_DEPO, ON_ROUTE, RETURNING_TO_DEPO

    /// РЕАЛИЗАЦИЯ МЕТОДОВ ПЕРЕХОДА КОНЕЧНОГО АВТОМАТА СОСТОЯНИЙ

    // МЕТОДЫ ХЕЛПЕРЫ ДЛЯ ФУНКЦИЙ ПЕРЕХОДА

    // Проверка на станцию депо
    bool isItDepo(AgglomerationContext& context);
    // Проверка на конечную станцию
    bool isItLastStation(AgglomerationContext& context);
    // Высадка пассажиров
    void disembarkationOfPassengers(AgglomerationContext& context);
    // Посадка пассажиров
    void boardingOfPassengers(AgglomerationContext& context);
    // метод разворота на конечной станции
    void updateDirectionIfTerminal(const AgglomerationContext& context);
    // Совершить движение
    void makeAMove(AgglomerationContext& context);
    //

    // обработчики перевод в состояние
    bool toInDepo(AgglomerationContext& context);
    bool toOnRoute(AgglomerationContext& context);
    bool toReturningToDepo(AgglomerationContext& context);
    /** Переход в состояние IN_TRANSPORT
     * не контролирует агент человека
     */

    // обработчики перевод из состояния
    bool fromInDepo(AgglomerationContext& context);
    bool fromOnRoute(AgglomerationContext& context);
    bool fromReturningToDepo(AgglomerationContext& context);
    /** Переход из состояний IN_TRANSPORT и WAIT_FOR_TRANSPORT
      * не контролирует агент человека
      */



    TransportType transportType;
    TransportState state = TransportState::IN_DEPO;

    uint32_t capacity = 100;
    uint32_t speed = 0;
    uint32_t lineId = 0;

    uint32_t currentIndexOfLine = 0;
    // направление движения по линии
    // true - по увеличению индекса элемента
    // false - по уменьшению индекса элемента
    bool direction = true;

    // Время в которое транспорт выезжает из депо
    uint32_t exitFromDepo = 0;
    // Время отправки в депо
    uint32_t entranceToDepo = 0;

    // Список пассажиров внутри транспорта
    std::vector<std::shared_ptr<Human>> passengers;

};

#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_AGENT_H
