//
// Created by mac on 26.09.2026.
//

#include "PathFinder.h"

#include <iostream>
#include <queue>

#include "Data/Agent/TransportPath/TransportPath.h"


PathFinder::PathFinder(const Agglomeration *inAgg, const TransportNetwork *inNetwork) {
    // Преобразование входных структур в один граф

    /// --- Формирование вершин
    uint32_t countRegions = inAgg->getRegionsCount();

    for (int id = 0; id < countRegions; id++) {
        const Region reg = inAgg->getRegionWithId(id);
        std::pair<uint32_t, uint32_t> position = inAgg->getRegionPosition(id);

        uint32_t x, y;
        x = position.first;
        y = position.second;

        Node node;
        node.id = id;
        node.x = x;
        node.y = y;

        nodes.push_back(node);
    }

    graph.clear();
    graph.resize(countRegions);

    // Получаем сформированные транспортные линии
    auto trLines = inNetwork->getLines();
    auto trNodes = inNetwork->getNodes();

    for (const auto& line : trLines) {
        // Если в линии меньше двух узлов, ребра построить нельзя
        if (line.route.size() < 2) {
            continue;
        }

        uint32_t speed = TransportConfig::transportSpeed[int(line.type)];

        // Проходим по цепочке узлов линии и связываем соседние узлы ребрами
        for (size_t j = 0; j < line.route.size() - 1; ++j) {
            // Извлекаем индексы узлов транспортной сети
            uint32_t networkNodeFrom = line.route[j];
            uint32_t networkNodeTo = line.route[j + 1];

            // Получаем координаты x, y для обоих узлов из транспортной сети
            int sX = static_cast<int>(trNodes[networkNodeFrom].x);
            int sY = static_cast<int>(trNodes[networkNodeFrom].y);
            int eX = static_cast<int>(trNodes[networkNodeTo].x);
            int eY = static_cast<int>(trNodes[networkNodeTo].y);

            // Расчет расстояния на сетке
            double dx = sX - eX;
            double dy = sY - eY;

            double regionSize = inAgg->getRegionSize();
            double length = std::hypot(dx, dy) * regionSize;

            // Преобразуем координаты сетки в реальные ID регионов агломерации
            uint32_t fromRegionId = inAgg->getRegionId(sX, sY);
            uint32_t toRegionId = inAgg->getRegionId(eX, eY);

            // Проверка на корректность ID регионов (защита от вылета за границы вектора graph)
            if (fromRegionId >= countRegions || toRegionId >= countRegions) {
                continue;
            }

            // Создаем ребро "Туда" (совпадает с направлением маршрута)
            Edge edgeTo;
            edgeTo.to = toRegionId;
            edgeTo.lineId = line.id; // Передаем ID маршрута линии
            edgeTo.direction = 1;    // Направление по увеличению индексов (true / 1)
            edgeTo.speed = speed;
            edgeTo.length = length;

            // Создаем ребро "Обратно" (обратное направление маршрута)
            Edge edgeFrom;
            edgeFrom.to = fromRegionId;
            edgeFrom.lineId = line.id; // Этот же ID маршрута
            edgeFrom.direction = 0;    // Направление по уменьшению индексов (false / 0)
            edgeFrom.speed = speed;
            edgeFrom.length = length;

            // Добавляем ребра в списки смежности соответствующих регионов
            graph[fromRegionId].push_back(edgeTo);
            graph[toRegionId].push_back(edgeFrom);
        }
    }


    /// --- Добавление ребер между соседними регионами (Пешие маршруты)
    for (int id = 0; id < countRegions; id++) {
        std::vector<uint32_t> neighborsId = inAgg->getNeighborsId(id);
        for (const auto& neighbor : neighborsId) {

            Edge edge;
            edge.to = neighbor;
            edge.lineId = -1; // -1 обозначает пешее ребро
            edge.direction = 0; // Для пешеходов направление не имеет значения
            edge.length = 1 * inAgg->getRegionSize();
            edge.speed = TransportConfig::transportSpeed[uint8_t(TransportType::Walk)];

            graph[id].push_back(edge);
        }
    }
}


void PathFinder::showGraph() {
    std::cout << "Show Graph" << std::endl;
    for (int from = 0; from < graph.size(); from++) {
        std::cout << "from " << from << '\n';
        for (auto& edge : graph[from]) {
            std::cout << " to " << edge.to;
            std::cout << " speed = " << edge.speed;
            std::cout << " length = " << edge.length;
            std::cout << " lineID " << edge.lineId;
            std::cout << " direction = " << edge.direction;
            std::cout << std::endl;
        }
    }
}

void PathFinder::showNodes() {
    std::cout << "Show Nodes" << std::endl;
    for (auto& node : nodes) {
        std::cout << "Node " << node.id;
        std::cout << " x = " << node.x << " y = " << node.y;
        std::cout << std::endl;
    }
}

TransportPath PathFinder::findPath(uint32_t start, uint32_t goal) {
    // 1. Проверка входных данных
    if (start >= nodes.size() || goal >= nodes.size()) {
        throw std::runtime_error(
            "Указанные районы выходят за границы агломерации."
        );
    }

    const double INF = std::numeric_limits<double>::infinity();

    std::vector<double> g(nodes.size(), INF);
    std::vector<int64_t> parent(nodes.size(), -1);

    // Новые контейнеры для отслеживания маршрутной информации ребер
    std::vector<int32_t> edgeLineId(nodes.size(), 0);
    std::vector<uint32_t> edgeDirection(nodes.size(), 0);

    std::priority_queue<
        QueueNode,
        std::vector<QueueNode>,
        std::greater<>
    > open;

    g[start] = 0.0;
    open.push({start, heuristic(start, goal)});

    // 2. Поиск кратчайшего пути
    while (!open.empty()) {
        const uint32_t current = open.top().id;
        const double currentF = open.top().f;
        open.pop();

        // Пропускаем устаревшие записи очереди
        if (currentF > g[current] + heuristic(current, goal)) {
            continue;
        }

        if (current == goal) {
            break;
        }

        for (const Edge& edge : graph[current]) {
            // Время движения в минутах
            const double travelTime = (edge.length / edge.speed) * 60.0;
            const double newG = g[current] + travelTime;

            if (newG < g[edge.to]) {
                g[edge.to] = newG;
                parent[edge.to] = current;

                // Фиксируем информацию о линии и направлении для этого узла
                edgeLineId[edge.to] = edge.lineId;
                edgeDirection[edge.to] = edge.direction;

                const double f = newG + heuristic(edge.to, goal);
                open.push({edge.to, f});
            }
        }
    }

    // 3. Если путь не найден, возвращаем пустой результат
    if (g[goal] == INF) {
        return TransportPath{};
    }

    // 4. Восстанавливаем последовательность вершин
    std::vector<uint32_t> pathNodes;

    for (int64_t v = static_cast<int64_t>(goal);
         v != -1;
         v = parent[v]) {
        pathNodes.push_back(static_cast<uint32_t>(v));
    }

    std::reverse(pathNodes.begin(), pathNodes.end());

    // 5. Восстанавливаем линии и направления для каждого ребра
    std::vector<int32_t> pathLines;
    std::vector<bool> pathDirections;

    size_t reserveSize = pathNodes.size() > 0 ? pathNodes.size() - 1 : 0;
    pathLines.reserve(reserveSize);
    pathDirections.reserve(reserveSize);

    // Идем по восстановленному пути слева направо
    for (size_t i = 1; i < pathNodes.size(); ++i) {
        uint32_t targetNode = pathNodes[i];
        pathLines.push_back(edgeLineId[targetNode]);

        // Преобразуем uint32_t (1 или 0) ребра в bool для TransportPath
        pathDirections.push_back(static_cast<bool>(edgeDirection[targetNode]));
    }

    // 6. Формируем результат
    TransportPath result;
    result.nodes = std::move(pathNodes);
    result.lineIds = std::move(pathLines);
    result.directions = std::move(pathDirections);

    return result;
}

