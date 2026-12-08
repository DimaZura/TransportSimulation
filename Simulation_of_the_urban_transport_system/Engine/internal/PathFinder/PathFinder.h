//
// Created by mac on 26.09.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_PATHFINDER_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_PATHFINDER_H
#include "Data/Agent/TransportPath/TransportPath.h"
#include "Data/Regions/Agglomeration/Agglomeration.h"
#include "Data/Transport/TransportNetwork/TransportNetwork.h"

/// Поисковик путей.
/// Ищет кратчайший путь между двумя районами и возвращает маршрут
class PathFinder {
public:
    PathFinder(const Agglomeration *inAgg, const TransportNetwork *inNetwork);

    /// Ищет кратчайший путь между двумя регионами (notes 2 пункт)
    /// возвращает массив регионов перемещения
    TransportPath findPath(uint32_t start, uint32_t goal);

    void showGraph();
    void showNodes();

private:
    /// Внутренняя структура вершины
    struct Node {
        uint32_t id;
        int x, y; // координаты на сетке
    };

    /// Внутренняя структура ребра
    struct Edge {
        uint32_t to;
        int32_t lineId;
        uint32_t direction;
        double length; // км
        double speed; // км/ч
    };

    /// Внутренняя структура очереди вершин (для A*)
    struct QueueNode {
        uint32_t id;
        double f; // g + h

        bool operator>(const QueueNode &other) const {
            return f > other.f;
        }
    };

    /// Список вершин
    std::vector<Node> nodes;
    /// Матрица графа (особ - между вершинами может быть несколько ребер)
    std::vector<std::vector<Edge> > graph;


    // Чебышёвское расстояние -> переводим в нижнюю
    // оценку времени движения
    double heuristic(uint32_t current, uint32_t goal) const {
        const Node &a = nodes[current];
        const Node &b = nodes[goal];

        double distance = std::max(
            std::abs(a.x - b.x),
            std::abs(a.y - b.y)
        );

        // максимальная возможная скорость в системе
        constexpr double MAX_SPEED = 400.0; // км/ч

        return distance / MAX_SPEED * 60.0; // минуты
    }
};


#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_PATHFINDER_H
