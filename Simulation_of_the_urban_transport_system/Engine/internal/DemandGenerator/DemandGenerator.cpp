//
// Created by mac on 26.09.2026.
//

#include "DemandGenerator.h"

#include <filesystem>
#include <iostream>
#include <ostream>

#include "Data/Agent/TransportPath/TransportPath.h"
#include "Engine/internal/PathFinder/PathFinder.h"

DemandGenerator::DemandGenerator(const Agglomeration *inAgg, const TransportNetwork *inNetwork) {
    agg = inAgg;
    network = inNetwork;

    pathFinder = new PathFinder(agg, network);
}

DemandGenerator::~DemandGenerator() {
    delete pathFinder;
}

void DemandGenerator::start(std::vector<std::shared_ptr<Human>>& people) {
    std::cout << "DemandGenerator::start is started" << std::endl;

    if (people.empty()) {
        throw std::runtime_error("Массив людей пуст");
    }
    regionsCount = agg->getRegionsCount();

    workRegionsCurrSize.assign(regionsCount, {0, false});
    freeRegionsCount = 0;

    // Считаем регионы, в которых вообще есть рабочие места.
    for (uint32_t id = 0; id < regionsCount; ++id) {
        const Region region = agg->getRegionWithId(id);

        if (region.getWorkSize() > 0) {
            ++freeRegionsCount;
        } else {
            workRegionsCurrSize[id].second = true;
        }
    }

    // Создаём индексы людей и перемешиваем их.
    std::vector<size_t> order(people.size());
    std::iota(order.begin(), order.end(), 0);

    std::shuffle(order.begin(), order.end(), rng);

    // Обрабатываем людей в случайном порядке.
    for (size_t index : order) {
        std::shared_ptr<Human> human = people[index];

        uint32_t homeReg = human->getCurrentRegion();
        int32_t workReg = findWorkRegion(homeReg);

        TransportPath path;

        if (workReg >= 0) {
            path = pathFinder->findPath(
                homeReg,
                static_cast<uint32_t>(workReg)
            );
            // path.complementTheReturnHome();
        } else {
            // Рабочих мест больше нет.
            path.nodes.push_back(homeReg);
        }

        human->setPath(path);
    }
}

int32_t DemandGenerator::findWorkRegion(uint32_t homeRegion) {
    if (freeRegionsCount == 0) {
        return -1;
    }

    const auto homePos = agg->getRegionPosition(homeRegion);
    const double homeX = homePos.first;
    const double homeY = homePos.second;

    std::vector<uint32_t> availableRegions;
    std::vector<double> weights;

    availableRegions.reserve(regionsCount);
    weights.reserve(regionsCount);

    const double sigma = std::max(workSigma, 0.001);
    const double denominator = 2.0 * sigma * sigma;

    for (uint32_t id = 0; id < regionsCount; ++id) {
        const Region region = agg->getRegionWithId(id);
        const uint32_t capacity = region.getWorkSize();
        const uint32_t assigned = workRegionsCurrSize[id].first;

        // Пропускаем регионы без свободных рабочих мест.
        if (assigned >= capacity) {
            continue;
        }

        const auto pos = agg->getRegionPosition(id);

        const double dx = static_cast<double>(pos.first) - homeX;
        const double dy = static_cast<double>(pos.second) - homeY;

        const double distanceSquared = dx * dx + dy * dy;

        const double gaussianWeight =
            std::exp(-distanceSquared / denominator);

        const uint32_t remaining = capacity - assigned;

        const double weight =
            gaussianWeight * static_cast<double>(remaining);

        availableRegions.push_back(id);
        weights.push_back(weight);
    }

    if (availableRegions.empty()) {
        return -1;
    }

    // Случайный выбор с учётом рассчитанных весов.
    std::discrete_distribution<size_t> distribution(
        weights.begin(),
        weights.end()
    );

    const size_t selectedIndex = distribution(rng);
    const uint32_t workReg = availableRegions[selectedIndex];

    // Занимаем одно рабочее место.
    ++workRegionsCurrSize[workReg].first;

    const Region selectedRegion = agg->getRegionWithId(workReg);

    if (workRegionsCurrSize[workReg].first >=
        selectedRegion.getWorkSize()) {
        workRegionsCurrSize[workReg].second = true;
        --freeRegionsCount;
    }

    return static_cast<int32_t>(workReg);
}
