#include "Tests.h"
#include "Data/AgglomerationContext/AgglomerationContext.h"
#include "Engine/internal/PathFinder/PathFinder.h"
#include "Engine/internal/PathTimeCalculator/PathTimeCalculator.h"

#include <fstream>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
}

void testRouteTimes() {
    std::ifstream aggFile("Tests/data/2/agg.txt"), netFile("Tests/data/2/network.txt");
    Agglomeration agg(aggFile);
    TransportNetwork network(netFile);
    PathFinder finder(&agg, &network);
    PathTimeCalculator timer(agg, network);

    require(timer.calculatePathTime(finder.findPath(0, 1), network) == 15, "Пешком 1 км за 15 минут");
    for (const bool forward : {true, false}) {
        // Поезд №0 идёт через районы 0, 6, 3. Длина линии sqrt(5) + sqrt(2) км.
        auto path = forward ? finder.findPath(0, 3) : finder.findPath(3, 0);
        require(timer.calculatePathTime(path, network) == 4, "Время поезда по двум перегонам");
        path.compressPath();
        require(timer.calculatePathTime(path, network) == 4, "Время поезда после сжатия пути");
    }
    const TransportPath mixed{{1, 0, 13}, {-1, 1}, {false, true}};
    require(timer.calculatePathTime(mixed, network) == 20, "Пеший участок и пересадка на автобус");
}

void testMixedBoardingQueue() {
    std::ifstream aggFile("Tests/data/transportStepInteractionTest/agg.txt");
    std::ifstream netFile("Tests/data/transportStepInteractionTest/network.txt");
    Agglomeration agg(aggFile);
    TransportNetwork network(netFile);
    MinHeap heap;
    std::unordered_map<uint32_t, TransportStop> stops;
    AgglomerationContext context(agg, network, heap, stops);
    auto& stop = context.transportStops[1];
    const auto type = TransportType::Train;
    auto enqueue = [&](int32_t line, bool forward) {
        auto human = std::make_shared<Human>(1);
        human->setPath({{1, forward ? 2u : 0u}, {line}, {forward}});
        human->setState(HumanState::WAIT_FOR_TRANSPORT);
        stop.addPassenger(human, type);
        return human;
    };
    const auto otherLine = enqueue(1, true);
    const auto first = enqueue(0, true);
    const auto reverse = enqueue(0, false);
    const auto second = enqueue(0, true);
    const auto last = enqueue(0, true);

    auto arrive = [&](bool forward, uint32_t capacity) {
        Transport train(0, type);
        train.setCapacity(capacity);
        train.setCurrentRegion(1);
        train.setCurrentIndexOfLine(1);
        train.setState(TransportState::ON_ROUTE);
        train.setDirection(forward);
        train.setEntranceToDepo(1440);
        train.step(context);
        return train.getPassengersCount();
    };
    require(arrive(true, 2) == 2, "Посадка при ограниченном числе мест");
    require(first->getState() == HumanState::IN_TRANSPORT && second->getState() == HumanState::IN_TRANSPORT,
            "Первыми садятся первые два пассажира нужного рейса");
    const auto& queue = stop.getQueue(type);
    require(queue.size() == 3 && queue[0] == otherLine && queue[1] == reverse && queue[2] == last,
            "Ожидающие сохраняют исходный порядок");
    require(arrive(false, 2) == 1 && reverse->getState() == HumanState::IN_TRANSPORT,
            "Посадка на обратный рейс");
    require(arrive(true, 2) == 1 && last->getState() == HumanState::IN_TRANSPORT,
            "Следующий рейс забирает оставшегося попутного пассажира");
    require(queue.size() == 1 && queue.front() == otherLine && otherLine->getState() == HumanState::WAIT_FOR_TRANSPORT,
            "Пассажир другой линии продолжает ждать");
}
