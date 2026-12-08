//
// Created by mac on 26.09.2026.
//

#include "PopulationInitializer.h"

void PopulationInitializer::initializePopulation(std::vector<std::shared_ptr<Human>> &people) const {
    std::cout << "PopulationInitializer::initializePopulation is started" << std::endl;

    if (agg == nullptr) {
        throw std::runtime_error("Agglomeration is nullptr");
    }

    const auto& regions = agg->getRegions();

    if (regions.empty() || regions[0].empty() || (regions.size() <= 1 && regions[0].size() <= 1)) {
        throw std::runtime_error("Агломерация должна быть больше одной клетки");
    }

    for (size_t i = 0; i < regions.size(); i++) {
        for (size_t j = 0; j < regions[0].size(); j++) {
            const auto& region = regions[i][j];

            for (int k = 0; k < region.getResidentsCount(); k++) {
                // Инициализируем людей с автоматическим умным указателем std::shared_ptr
                auto human = std::make_shared<Human>(region.getId());
                people.push_back(human);
            }
        }
    }

    if (people.empty()) {
        throw std::runtime_error("В агломерации отсутствуют жилые помещения");
    }
}
