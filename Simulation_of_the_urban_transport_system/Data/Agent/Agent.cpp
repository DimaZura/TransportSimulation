//
// Created by mac on 18.09.2026.
//

#include "Agent.h"

#include <iostream>
#include <ostream>
#include <algorithm>
#include "Data/AgglomerationContext/AgglomerationContext.h"


void incrementIndexOfPath();


///
///     BaseAgent
///

uint32_t BaseAgent::generateNextId() {
    static uint32_t globalCounter = 0;
    return globalCounter++;
}

void BaseAgent::show() {
    std::cout << "BaseAgent::show()" << std::endl;
}

void BaseAgent::saveLogs(ModelData &data, AgglomerationContext &context) {
    std::cout << "BaseAgent::saveLogs()" << std::endl;
}

///
///     Human
///


/**
 *  Методы для будущей доработки - разрешение конфликтов
 */
MoveRequest Human::move(AgglomerationContext& context) {MoveRequest request;return request;}

/**
 * @brief Проверяет наличие якорной точки и
 * при наличии устанавливает время ожидания и
 * состояние агенту
 * @return true, точка найдена.
 *         false, точка не найдена.
 */

bool Human::tryPathAnchor() {
    if ((pathAnchors.size() >= nexAnchorIndex+1) &&  pathAnchors[nexAnchorIndex].regionId == currentRegion) {
        this->setWaitFor(pathAnchors[nexAnchorIndex].time);
        this->setState(pathAnchors[nexAnchorIndex].state);
        nexAnchorIndex++;
        return true;
    }
    return false;
}


/**
 * @brief Выполняет проверку на завершение пути
 * @return true, это конец пути.
 *         false, путь не завершен.
 */
bool Human::isPathFinished() {
        return path.nodes.empty() || (currentIndexOfPath + 1 >= path.nodes.size());
}

/**
 * @brief Выполняет определение типа следующего сегмента
 * @param context Ссылка на глобальный контекст симуляции.
 * @return TransportType Тип следующего сегмента
 */
TransportType Human::getCurrentSegmentTransportType(AgglomerationContext& context) {
    int32_t lineId = this->path.lineIds[currentIndexOfPath];
    TransportType currentSegmentType;
    if (lineId == -1) {
        currentSegmentType = TransportType::Walk;
    }
    else {
        currentSegmentType= context.network.getLines()[lineId].type;
    }
    return currentSegmentType;
}



/**
 * @brief Выполняет перевод в состояние HumanState::HOME
 * @param context Ссылка на глобальный контекст симуляции.
 * @return true, если агента нужно вернуть в minHeap (он активен).
 *         false, если агент перешел в пассивное состояние (остановка/транспорт) и куча должна о нем забыть.
 */
bool Human::toHomeState(AgglomerationContext &context) {
    this->setState(HumanState::HOME);
    // TODO в доработке дом может стать не конечным узлом
    return false;
}

/**
 * @brief Выполняет перевод в состояние HumanState::WORK
 * @param context Ссылка на глобальный контекст симуляции.
 * @return true, если агента нужно вернуть в minHeap (он активен).
 *         false, если агент перешел в пассивное состояние (остановка/транспорт) и куча должна о нем забыть.
 */
bool Human::toWorkState(AgglomerationContext &context) {
    this->setState(HumanState::WORK);
    this->incrementIndexOfPath();
    
    return true;
}

/**
 * @brief Выполняет перевод в состояние HumanState::WALK
 * @param context Ссылка на глобальный контекст симуляции.
 * @return true, если агента нужно вернуть в minHeap (он активен).
 *         false, если агент перешел в пассивное состояние (остановка/транспорт) и куча должна о нем забыть.
 */
bool Human::toWalkState(AgglomerationContext &context) {
    uint32_t nodeA = 0;
    uint32_t nodeB = 10000;

    nodeA = this->path.nodes[currentIndexOfPath];
    this->setState(HumanState::WALK);
    this->incrementIndexOfPath();

    nodeB = this->path.nodes[currentIndexOfPath];
    uint32_t travelTime = context.timeToTravelStraightLine(nodeA, nodeB, TransportType::Walk);
    this->setWaitFor(context.time + travelTime);
    
    return true;
}

/**
 * @brief Выполняет перевод в состояние HumanState::WAIT_FOR_TRANSPORT
 * @param context Ссылка на глобальный контекст симуляции.
 * @return true, если агента нужно вернуть в minHeap (он активен).
 *         false, если агент перешел в пассивное состояние (остановка/транспорт) и куча должна о нем забыть.
 */
bool Human::toWaitForTransportState(AgglomerationContext &context, uint32_t stopNodeId, TransportType segmentType) {
    this->state = HumanState::WAIT_FOR_TRANSPORT;

    auto stopIt = context.transportStops.find(stopNodeId);
    if (stopIt != context.transportStops.end()) {
        // Добавление человека на остановку
        stopIt->second.addPassenger(shared_from_this(), segmentType);
        return false;
    } else {
        std::cerr << "[Ошибка] Human::step: На узле " << stopNodeId << " не найдена остановка! Линия: " << __LINE__ << "\n";
        // Если остановки нет из-за ошибки карты, переводим в WALK, чтобы симуляция не зависла
        this->state = HumanState::WALK;
        this->setWaitFor(context.time + 1440);
        return true;
    }
}

/**
 * @brief Выполняет перевод из состояния HumanState::HOME
 * @param context Ссылка на глобальный контекст симуляции.
 * @return true, если агента нужно вернуть в minHeap (он активен).
 *         false, если агент перешел в пассивное состояние (остановка/транспорт) и куча должна о нем забыть.
 */
bool Human::fromHomeState(AgglomerationContext& context) {

    TransportType currentSegmentType = this->getCurrentSegmentTransportType(context);
    uint32_t nextNodeId = this->path.nodes[currentIndexOfPath+1];
    uint32_t currentNodeId = this->path.nodes[currentIndexOfPath];


    bool result = false;

    switch (currentSegmentType) {
        case TransportType::Walk: {
            result = toWalkState(context);
            break;
        }
        default: {
            result = toWaitForTransportState(context, currentNodeId, currentSegmentType);
            break;
        }
    }

    return result;
}

/**
 * @brief Выполняет перевод из состояния HumanState::WORK
 * @param context Ссылка на глобальный контекст симуляции.
 * @return true, если агента нужно вернуть в minHeap (он активен).
 *         false, если агент перешел в пассивное состояние (остановка/транспорт) и куча должна о нем забыть.
 */

bool Human::fromWorkState(AgglomerationContext& context) {

    TransportType currentSegmentType = this->getCurrentSegmentTransportType(context);
    uint32_t nextNodeId = this->path.nodes[currentIndexOfPath+1];
    uint32_t currentNodeId = this->path.nodes[currentIndexOfPath];


    bool result = false;

    switch (currentSegmentType) {
        case TransportType::Walk: {
            result = toWalkState(context);
            break;
        }
        default: {
            result = toWaitForTransportState(context, currentNodeId, currentSegmentType);
            break;
        }
    }

    return result;
}

/**
 * @brief Выполняет перевод из состояния HumanState::WALK
 * @param context Ссылка на глобальный контекст симуляции.
 * @return true, если агента нужно вернуть в minHeap (он активен).
 *         false, если агент перешел в пассивное состояние (остановка/транспорт) и куча должна о нем забыть.
 */
bool Human::fromWalkState(AgglomerationContext &context) {

    TransportType currentSegmentType = this->getCurrentSegmentTransportType(context);
    uint32_t nextNodeId = this->path.nodes[currentIndexOfPath+1];
    uint32_t currentNodeId = this->path.nodes[currentIndexOfPath];

    bool result = false;

    switch (currentSegmentType) {
        case TransportType::Walk: {
            result = toWalkState(context);
            break;
        }
        default: {
            result = toWaitForTransportState(context, currentNodeId, currentSegmentType);
            break;
        }
    }

    return result;
}

/**
 * @brief Выполняет симуляционный шаг для человека.
 * @param context Ссылка на глобальный контекст симуляции.
 * @return true, если агента нужно вернуть в minHeap (он активен).
 *         false, если агент перешел в пассивное состояние (остановка/транспорт) и куча должна о нем забыть.
 */
bool Human::step(AgglomerationContext& context) {

    // Попытка найти якорную точку на этом регионе
    if (tryPathAnchor()) return true;

    // Проверка на завершение маршрута
    if (this->isPathFinished()) {
        // Мы пришли в конечную точку всего маршрута (например, вернулись домой в конце суток)
        this->state = HumanState::HOME;
        this->setWaitFor(24*60); // Засыпаем надолго (например, до следующих суток)
        return false;
    }

    bool result = false;

    switch (state) {
        // --- АГЕНТ ВЫХОДИТ ИЗ ДОМА / С РАБОТЫ ---
        case HumanState::HOME: {
            result = fromHomeState(context);
            break;
        }
        case HumanState::WORK: {
            result = fromWalkState(context);
            break;
        }
        // --- АГЕНТ УЖЕ ИДЕТ ПЕШКОМ ПО УЛИЦЕ ---
        case HumanState::WALK: {
            result = fromWorkState(context);
            break;
        }
        default: break;
    }
    return result;
}


/**
 * @brief Выполняет отображение агента человека.
 */
void Human::show() {
    std::cout << "Human №" << this->id << " Region - " << this->currentRegion << "\n";
    if (!path.nodes.empty()) {
        path.show();
    }

    if (!pathAnchors.empty()) {
        std::cout << "Path Anchors\n";
        for (auto pathAnchor : pathAnchors) {
            std::cout << "node: " << pathAnchor.regionId << " time: " << pathAnchor.time << "\n";
        }
    }
}

/**
 * @brief Выполняет сохранение лога человека
 * @param data объект записи сохранений
 * @param context Ссылка на глобальный контекст симуляции.
 */
void Human::saveLogs(ModelData &data, AgglomerationContext &context) {

}

/**
 * @brief Иерархически вызывает метод до-построения пути.
 */
void Human::complementTheReturnHome() {
    path.complementTheReturnHome();
}

/**
 * @brief Выполняет проверку - является ли nodeId следующим
 * узлом пути человека.
 * @param nodeId Ссылка на глобальный контекст симуляции.
 * @return true, если является.
 *         false, если не соответствует.
 */
bool Human::isItNextNode(uint32_t nodeId) {
    // Достигнут конец пути
    if (currentIndexOfPath+1 > path.nodes.size()) return false;

    // Вершины совпали
    if (path.nodes[currentIndexOfPath+1] == nodeId) return true;

    return false;
}

/**
 * @brief Выполняет проверку - подходит ли транспорт с
 * указанными параметрами человеку в данный момент.
 * @param lineId Индекс линии.
 * @param direction Направление движения транспорта.
 * @return true, если подходит.
 *         false, если не подходит.
 */
bool Human::isItSuitableTransport(int32_t lineId, bool direction) {
    // 1. Проверяем текущее состояние. Человек должен физически стоять на остановке и ждать.
    if (this->state != HumanState::WAIT_FOR_TRANSPORT) {
        return false;
    }

    // 2. Безопасная проверка границ: не вышли ли мы за пределы маршрута
    if (currentIndexOfPath >= path.lineIds.size() || currentIndexOfPath >= path.directions.size()) {
        return false;
    }

    // 3. Сверяем параметры подъехавшего транспорта с тем, что запланировано в TransportPath
    // Человек садится только если совпадает И номер маршрута, И направление движения
    if (path.lineIds[currentIndexOfPath] == lineId && path.directions[currentIndexOfPath] == direction) {
        return true;
    }

    return false;
}


/**
 * @brief Выполняет операцию совершения шага агентом по пути
 */
void Human::incrementIndexOfPath() {
    // // В регионе куда пришел агент есть якорная точка
    // if ((pathAnchors.size() >= nexAnchorIndex+1) &&  pathAnchors[nexAnchorIndex].regionId == currentRegion) {
    //     this->setWaitFor(pathAnchors[nexAnchorIndex].time);
    //     nexAnchorIndex++;
    // }

    currentIndexOfPath++;
    this->currentRegion = path.nodes[currentIndexOfPath];
}

/**
 * @brief Выполняет операцию добавления якорной точки
 * @param inNodeId Индекс нода.
 * @param inTime Время ожидания в этом ноде.
 * @return true, если подходит.
 *         false, если не подходит.
 */
void Human::addPathAnchor(uint32_t inNodeId, uint32_t inTime, HumanState setState) {
    PathAnchor pathAnchor(inNodeId, inTime, setState);
    pathAnchors.push_back(pathAnchor);
}

///
///     Transport
///

Transport::Transport(TransportType type) : BaseAgent() {
    transportType = type;
    capacity = TransportConfig::transportCapacity[uint8_t(type)];
    speed = TransportConfig::transportSpeed[uint8_t(type)];
}

Transport::Transport(uint32_t inLineId, TransportType type) : BaseAgent() {
    transportType = type;
    lineId = inLineId;
    capacity = TransportConfig::transportCapacity[uint8_t(type)];
    speed = TransportConfig::transportSpeed[uint8_t(type)];

}

MoveRequest Transport::move(AgglomerationContext& context) {return MoveRequest();}

bool Transport::isItDepo(AgglomerationContext &context) {
    return this->currentIndexOfLine == 0 ||
            this->isItLastStation(context);
}

bool Transport::isItLastStation(AgglomerationContext& context) {
    const auto& currentLine = context.network.getLines()[lineId];
    return(currentIndexOfLine + 1 >= currentLine.route.size());
}

// ФАЗА ВЫСАДКИ ПАССАЖИРОВ
void Transport::disembarkationOfPassengers(AgglomerationContext& context) {
    uint32_t currentRegionNodeId = this->getCurrentRegion();

    // Проходим по всем пассажирам внутри транспорта
    auto passengerIt = passengers.begin();
    while (passengerIt != passengers.end()) {
        auto human = std::dynamic_pointer_cast<Human>(*passengerIt);

        // Если человек доехал до узла, который является его целью/пересадкой
        if (human && human->isItNextNode(currentRegionNodeId)) {

            // "Воскрешаем" человека: меняем стейт на WALK (пешком до работы/дома)
            human->setState(HumanState::WALK);

            // Выставляем время пробуждения прямо сейчас, чтобы он пошел на этом же шаге
            human->setWaitFor(context.time);
            human->incrementIndexOfPath();

            // САМИ возвращаем агента-человека в глобальную кучу симуляции
            context.minHeap.push(human);

            // Удаляем пассажира из вектора автобуса
            passengerIt = passengers.erase(passengerIt);
        } else {
            ++passengerIt;
        }
    }
}

// ФАЗА ПОСАДКИ ПАССАЖИРОВ
void Transport::boardingOfPassengers(AgglomerationContext& context) {
    auto stop = context.transportStops.find(getCurrentRegion());
    if (stop == context.transportStops.end() || passengers.size() >= capacity) return;

    auto& queue = stop->second.getQueue(transportType);
    // Обходим очередь в порядке прибытия. Оставшиеся пассажиры сохраняют свои места.
    std::erase_if(queue, [&](const std::shared_ptr<BaseAgent>& agent) {
        if (passengers.size() >= capacity) return false;
        auto human = std::dynamic_pointer_cast<Human>(agent);
        if (!human || !human->isItSuitableTransport(lineId, direction)) return false;

        passengers.push_back(human);
        human->setState(HumanState::IN_TRANSPORT);
        return true;
    });
}

void Transport::updateDirectionIfTerminal(const AgglomerationContext& context) {
    const auto& currentLine = context.network.getLines()[lineId];
    if (currentLine.route.size() < 2) return;

    // 1. Приехали на конечную станцию (индекс N-1), двигаясь вперед (true) -> сразу разворачиваемся
    if (currentIndexOfLine == currentLine.route.size() - 1 && direction == true) {
        direction = false;
    }
    // 2. Приехали на начальную станцию (индекс 0), двигаясь назад (false) -> сразу разворачиваемся
    else if (currentIndexOfLine == 0 && direction == false) {
        direction = true;
    }
}


// ФАЗА ПЕРЕМЕЩЕНИЯ
// возвращает nextNodeId
void Transport::makeAMove(AgglomerationContext& context) {
    const auto& currentLine = context.network.getLines()[lineId];
    if (currentLine.route.size() < 2) return;


    uint32_t currentNetworkNodeId = currentLine.route[currentIndexOfLine];
    const auto& currentNetNode = context.network.getNodes()[currentNetworkNodeId];
    uint32_t currentRegionId = context.agg.getRegionId(currentNetNode.x, currentNetNode.y);


    // Просто сдвигаем индекс по уже актуальному направлению
    if (direction) {
        currentIndexOfLine++;
    } else {
        currentIndexOfLine--;
    }

    // Получаем ID узла транспортной сети и переводим его в ID региона агломерации (TODO в хэш таблицу)
    uint32_t nextNetworkNodeId = currentLine.route[currentIndexOfLine];
    const auto& nextNetNode = context.network.getNodes()[nextNetworkNodeId];
    uint32_t nextRegionId = context.agg.getRegionId(nextNetNode.x, nextNetNode.y);

    uint32_t travelTime = context.timeToTravelStraightLine(currentRegionId, nextRegionId, this->getTransportType());

    if (travelTime == 0) {
        std::cerr << "Transport::makeAMove:Ошибка - время перемещения транспорта = 0" << std::endl;
    };
    this->setWaitFor(this->waitFor + travelTime);
    this->setCurrentRegion(nextRegionId);
}


bool Transport::toInDepo(AgglomerationContext& context) {
    this->setState(TransportState::IN_DEPO);

    // Время отправки не пришло
    if (context.time < this->entranceToDepo) {
        std::cerr << "Transport::toInDepo Агент транспорта намерен уйти в депо, но время еще не пришло";
        return true;
    }

    // провести высадку пассажиров
    this->disembarkationOfPassengers(context);

    if (this->getPassengersCount() > 0) {
        std::cerr << "Transport::toInDepo транспорт отправляется в депо с пассажирами";
        return true;
    }

    return false;
}

bool Transport::toOnRoute(AgglomerationContext &context) {
    this->setState(TransportState::ON_ROUTE);

    this->updateDirectionIfTerminal(context);
    this->disembarkationOfPassengers(context);
    this->boardingOfPassengers(context);
    this->makeAMove(context);


    return true;
}

bool Transport::toReturningToDepo(AgglomerationContext &context) {
    this->setState(TransportState::RETURNING_TO_DEPO);

    this->updateDirectionIfTerminal(context);
    this->disembarkationOfPassengers(context);
    this->boardingOfPassengers(context);
    this->makeAMove(context);


    return true;
}


bool Transport::fromInDepo(AgglomerationContext &context) {
    // Время выхода из депо еще не пришло
    if (context.time < this->exitFromDepo) {
        std::cerr << "Transport::fromInDepo Агент транспорта был вызван раньше чем пришло время exitFromDepo";
        this->setWaitFor(this->exitFromDepo);
        return true;
    }

    // TODO рассмотреть пограничные случаи
    // Транспорт закончил смену
    if (context.time > this->entranceToDepo) {
        std::cerr << "Transport::fromInDepo Агент транспорта был вызван после времени entranceToDepo";
        this->setWaitFor(this->exitFromDepo);
        return false;

    }
    uint32_t currentRegionId = this->getCurrentRegion();

    return this->toOnRoute(context);

}

bool Transport::fromOnRoute(AgglomerationContext &context) {
    if (context.time >= this->entranceToDepo) {
        return this->toReturningToDepo(context);
    }

    return this->toOnRoute(context);
}

bool Transport::fromReturningToDepo(AgglomerationContext &context) {
    if (this->isItDepo(context)) {
        return this->toInDepo(context);
    }

    return this->toReturningToDepo(context);
}

/**
 * @brief Выполняет симуляционный шаг для транспорта.
 * @param context Ссылка на глобальный контекст симуляции.
 * @return true, если агента нужно вернуть в minHeap (он активен).
 *         false, если агент перешел в пассивное состояние (остановка/транспорт) и куча должна о нем забыть.
 */
bool Transport::step(AgglomerationContext& context) {

    switch (this->state) {

        case TransportState::RETURNING_TO_DEPO: {
           this->fromReturningToDepo(context);
            break;
        }
        case TransportState::ON_ROUTE: {
            this->fromOnRoute(context);

            // Рассчитываем время перегона междуcurrentNodeId и nextNodeId
            // uint32_t travelTime = 20;// context.roadGraph.getTravelTime(currentNodeId, nextNodeId, this->transportType);
            // // Назначаем время просыпания транспорта в куче ровно тогда, когда он доедет
            // this->setWaitFor(context.time + travelTime);
            break;
        }

        case TransportState::IN_DEPO: {
            this->fromInDepo(context);
            break;
        }
    }

    return true; // Транспорт ВСЕГДА возвращается в minHeap, он никогда не становится пассивным
}

/**
 * @brief Выполняет сохранение лога человека
 * @param data объект записи сохранений
 * @param context Ссылка на глобальный контекст симуляции.
 */
void Transport::saveLogs(ModelData &data, AgglomerationContext &context) {
    WorkloadPoint workloadPoint;
    workloadPoint.time = context.time;
    workloadPoint.workout = this->getPassengersCount();


}

/**
 * @brief Добавляет пассажира в список пассажиров транспорта.
 * @param passenger .
 * @return true, если агента нужно вернуть в minHeap (он активен).
 *         false, если агент перешел в пассивное состояние (остановка/транспорт) и куча должна о нем забыть.
 */
bool Transport::addPassenger(const std::shared_ptr<Human>& passenger) {
    if (passengers.size() < capacity) {
        passengers.push_back(passenger);
        return true;
    }
    return false; // Автобус полон
}

/**
 * @brief Удаляет конкретного пассажира по его ID.
 * @param passengerId Идентификатор пассажира, которого нужно удалить.
 * @return std::shared_ptr<Human> Указатель на удаленного человека (чтобы вернуть его в кучу симуляции),
 *         или nullptr, если пассажир с таким ID не найден в транспорте.
 */
std::shared_ptr<Human> Transport::removePassenger(uint32_t passengerId) {
    // Ищем пассажира напрямую в векторе людей без кастов типов данных
    auto it = std::find_if(passengers.begin(), passengers.end(),
        [passengerId](const std::shared_ptr<Human>& human) {
            return human && human->getId() == passengerId;
        });

    if (it != passengers.end()) {
        std::shared_ptr<Human> removedPassenger = *it;
        passengers.erase(it); // Удаляем из вектора транспорта
        return removedPassenger;  // Возвращаем наружу для дальнейшей интеграции
    }

    return nullptr;
}


/**
 * @brief Высаживает всех пассажиров, у которых текущий узел совпадает с их целью.
 * @param currentNodeId Индекс текущего узла (остановки), где находится транспорт.
 * @return std::vector<std::shared_ptr<Human>> Список высаженных агентов-людей, которых нужно вернуть в кучу.
 */
std::vector<std::shared_ptr<Human>> Transport::dischargePassengersAtNode(uint32_t currentNodeId) {
    std::vector<std::shared_ptr<Human>> discharged;

    // Используем идиому Erase-Remove без лишних кастов типов данных
    auto it = std::remove_if(passengers.begin(), passengers.end(),
        [currentNodeId, &discharged](const std::shared_ptr<Human>& human) {
            // Защита от nullptr (на всякий случай)
            if (!human) return false;

            // Вызываем ваш метод проверки маршрута у человека
            if (human->isItNextNode(currentNodeId)) {
                discharged.push_back(human); // Запоминаем, кого высадили
                return true;                 // Помечаем на удаление из вектора автобуса
            }
            return false;
        });

    // Очищаем вектор транспорта от ушедших пассажиров
    passengers.erase(it, passengers.end());

    return discharged; // Возвращаем список тех, кто вышел
}

/**
 * @brief Выполняет отображение агента человека.
 */
void Transport::show() {
    std::cout << "Transport №" << this->id << " Region - " << this->currentRegion << "\n";
    std::cout << "Capacity: " << capacity << " Speed: " << speed << "\n";
    std::cout << "LineId: " << this->lineId << "\n";
    std::cout << "ExitFromDepo: " << this->exitFromDepo << "\n";
    std::cout << "EntranceToDepo: " << this->entranceToDepo << "\n";
}



