//
// Created by mac on 26.09.2026.
//

#include "Model.h"

#include "Data/Logs/FraimLog/FraimLog.h"
#include "Data/TransportStop/TransportStop.h"




Model::Model(std::vector<std::shared_ptr<BaseAgent>>& inAgents, Agglomeration& agg, TransportNetwork& network) : network(network), agg(agg) {
    // Задание кучи
    std::cout << "Model задание кучи" << std::endl;
    for (auto &agent : inAgents) {
        minHeap.push(agent);
    }

    // auto agent = minHeap.getTop();
    // agent->show();
}

ModelData Model::start() {
    std::cout << "Model::start is started" << std::endl;

    ModelData mData;

    // Создание хэш таблицы для быстрого доступа к остановке по id региона
    std::unordered_map<uint32_t, TransportStop> transportStops;
    // инициализация транспортных остановок
    for (auto &node : network.getNodes()) {
        uint32_t regionId = agg.getRegionId(node.x, node.y);
        auto capacity = node.getCapacity();

        TransportStop transportStop(regionId, capacity);
        transportStops.insert({regionId, transportStop});
    }

    AgglomerationContext context(agg, network, minHeap, transportStops);


    Loop(context, mData);

    return mData;
}

void Model::Loop(AgglomerationContext& context, ModelData& mData) {
    std::cout << "Model::Loop is started" << std::endl;
    // Цикл по минутам суток (например, от 0 до 1440)
    for (uint32_t time = 0; time <= 60 * 24; ++time) {
        // std::cout << "time " << time << std::endl;
        int countMOvedInSteps = 0;
        context.time = time; // Обновляем системное время

        // Извлекаем из кучи вообще всех, кто должен очнуться на этой минуте
        while (!minHeap.empty() && minHeap.getTop()->getWaitFor() <= time) {
            countMOvedInSteps++;
            std::shared_ptr<BaseAgent> agent = minHeap.getTop();
            minHeap.pop();

            // Агент сразу выполняет действие (ходит, сажает людей).
            // Никаких промежуточных векторов и MoveRequest.
            bool addToHeap = agent->step(context);

            // Если после выполнения шага агент остался активным (не сел в автобус)
            // возвращаем его в кучу. Внутри step() он уже обновил свое nextEventTime.
            if (addToHeap) {

                /// Сохранение информации об агенте
                agent->saveLogs(mData, context);
                minHeap.push(agent);
            }
        }

        // Сохраняем информации о внешней среде
        this->addFrameState(mData, context);
    }
}

void Model::addFrameState(ModelData& mData, AgglomerationContext &context) {

    /// Сохранение информации об остановках

    auto stops = context.transportStops;
    for (auto [regId, stop] : stops) {
        uint32_t workout = stop.getPassengersCount();
          if (workout > 0) {
              WorkloadPoint workloadPoint;
              workloadPoint.time = context.time;
              workloadPoint.workout = workout;

              mData.addStopWorkload(workloadPoint, regId);
          }
    }



}
