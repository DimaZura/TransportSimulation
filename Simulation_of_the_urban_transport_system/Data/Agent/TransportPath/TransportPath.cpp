//
// Created by mac on 07.10.2026.
//

#include "TransportPath.h"


void TransportPath::show() {
    std::cout << "TransportPath" << std::endl;
    std::cout << "nodes: ";
    for (auto node : nodes) {
        std::cout << node << " ";
    }
    std::cout << std::endl;

    std::cout << "lineId: ";
    for (auto lineId : lineIds) {
        std::cout << lineId << " ";
    }
    std::cout << std::endl;

    std::cout << "directions: ";
    for (auto direction : directions) {
        std::cout << direction << " ";
    }
    std::cout << std::endl;
}

void TransportPath::complementTheReturnHome() {
    // Если путь пустой или состоит из одного узла, возвращаться некуда
    if (nodes.size() <= 1) {
        return;
    }

    // 1. Достраиваем узлы (nodes)
    // Копируем узлы в обратном порядке, пропуская текущую точку разворота (последний элемент)
    size_t currentNodesCount = nodes.size();
    nodes.reserve(currentNodesCount * 2 - 1);

    for (size_t i = currentNodesCount - 1; i > 0; --i) {
        nodes.push_back(nodes[i - 1]);
    }

    // 2. Достраиваем идентификаторы линий (lineId)
    // Обратный путь проходит по тем же линиям в обратном порядке ребер
    size_t currentLinesCount = lineIds.size();
    lineIds.reserve(currentLinesCount * 2);

    for (size_t i = currentLinesCount; i > 0; --i) {
        lineIds.push_back(lineIds[i - 1]);
    }

    // 3. Достраиваем направления движения (direction) с ИНВЕРСИЕЙ
    // Так как мы едем назад, направление на каждом транспортном сегменте меняется на противоположное
    size_t currentDirectionsCount = directions.size();
    directions.reserve(currentDirectionsCount * 2);

    for (size_t i = currentDirectionsCount; i > 0; --i) {
        // Записываем противоположное направление (!direction)
        directions.push_back(!directions[i - 1]);
    }
}

void TransportPath::compressPath() {
    if (lineIds.empty() || nodes.size() <= 1) {
        return;
    }

    std::vector<uint32_t> compressedNodes;  // Изменено на int32_t
    std::vector<int32_t> compressedLines;  // Изменено на int32_t
    std::vector<bool> compressedDirections;

    compressedNodes.push_back(nodes[0]);
    size_t totalEdges = lineIds.size();

    for (size_t i = 0; i < totalEdges; ++i) {
        int32_t currentLine = lineIds[i];
        bool currentDir = directions[i];

        bool isLastEdge = (i == totalEdges - 1);

        // Условие пересадки:
        // 1. Изменился ID линии или направление
        // 2. ИЛИ текущее ребро пешее (его нельзя сжимать)
        // 3. ИЛИ следующее ребро пешее (на него нельзя накладывать сжатие)
        bool isTransferPoint = false;
        if (!isLastEdge) {
            if (lineIds[i + 1] != currentLine || directions[i + 1] != currentDir ||
                currentLine == -1 || lineIds[i + 1] == -1) {
                isTransferPoint = true;
                }
        }

        if (isLastEdge || isTransferPoint) {
            compressedNodes.push_back(nodes[i + 1]);
            compressedLines.push_back(currentLine);
            compressedDirections.push_back(currentDir);
        }
    }

    nodes = std::move(compressedNodes);
    lineIds = std::move(compressedLines);
    directions = std::move(compressedDirections);
}


int32_t TransportPath::getLastNode() const {
    if (nodes.empty()) {
        return -1;
    }

    return nodes[nodes.size() - 1];
}
