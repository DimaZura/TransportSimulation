//
// Created by mac on 16.10.2026.
//

#include "PopulationScheduleGenerator.h"


// params:
// @people - ссылка на массив людей
void PopulationScheduleGenerator::start(std::vector<std::shared_ptr<Human>>& people) {
    std::cout << "PopulationScheduleGenerator::start is started" << std::endl;

    uint32_t exitTime = 8*60;
    uint32_t endWork = 17*60;

    for (auto& human : people) {
        auto& path = human->getPath();
        uint32_t pathTime = timeCalculator.calculatePathTime(path, network);
        // std::cout << "pathTime: " << pathTime << "\n";

        // Определяем когда агент должен выйти, чтобы успеть доехать до работы
        const uint32_t currentExitTime = pathTime < exitTime ? exitTime - pathTime : 0;

        // назначаем агенту начальное время
        human->setWaitFor(currentExitTime);

        // определяем конечную вершину пути
        uint32_t lastPathNode = path.getLastNode();

        human->addPathAnchor(lastPathNode, endWork, HumanState::WORK);

        // достраиваю путь до дома
        human->complementTheReturnHome();
        path.compressPath();
    }
}
