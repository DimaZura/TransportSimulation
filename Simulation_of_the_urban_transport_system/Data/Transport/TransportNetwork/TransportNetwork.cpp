//
// Created by mac on 18.09.2026.
//

#include "TransportNetwork.h"
#include <fstream>
#include <iostream>
#include <map>
#include <unordered_set>
#include <sstream>

TransportNetwork::TransportNetwork(std::ifstream &input) {
    read(input);
}


void TransportNetwork::read(std::ifstream& input, bool log) {
    if (!input.is_open() || !input.good()) {
        throw std::runtime_error(
            "Ошибка чтения сети: файл не открыт или недоступен для чтения."
        );
    }

    // Считывает одну непустую строку и проверяет число значений.
    std::size_t lineNumber = 0;

    auto readRow = [&](std::size_t expected,
                       const std::string& description) {
        std::string line;

        while (std::getline(input, line)) {
            ++lineNumber;

            // Пропускаем пустые строки, но учитываем их номера
            if (line.find_first_not_of(" \t\r") != std::string::npos) {
                break;
            }
        }

        if (!input && line.find_first_not_of(" \t\r") == std::string::npos) {
            throw std::runtime_error(
                "Ошибка чтения сети: строка " +
                std::to_string(lineNumber + 1) +
                " - неожиданный конец файла при чтении: " + description
            );
        }

        std::istringstream row(line);
        long long value;
        std::vector<long long> values;

        while (row >> value) {
            values.push_back(value);
        }

        if (values.size() != expected) {
            throw std::runtime_error(
                "Ошибка чтения сети: строка " +
                std::to_string(lineNumber) +
                " - поле \"" + description +
                "\" должно содержать " + std::to_string(expected) +
                " значений, получено " + std::to_string(values.size()) + "."
            );
        }

        return values;
    };

    auto readNonNegative = [&](const std::string& description) -> size_t {
        const auto row = readRow(1, description);

        if (row[0] < 0 ||
            static_cast<unsigned long long>(row[0]) >
                std::numeric_limits<size_t>::max()) {
            throw std::runtime_error(
                "Ошибка чтения сети: некорректное значение «" +
                description + "»."
            );
        }

        return static_cast<size_t>(row[0]);
    };

    auto checkId = [&](long long value, const std::string& description) {
        if (value < 0 ||
            static_cast<unsigned long long>(value) >
                std::numeric_limits<uint32_t>::max()) {
            throw std::runtime_error(
                "Ошибка чтения сети: недопустимый ID (" +
                description + ")."
            );
        }
    };

    std::vector<TransportNode> newNodes;
    std::vector<TransportLine> newLines;
    std::unordered_set<uint32_t> nodeIds;
    std::unordered_set<uint32_t> lineIds;

    // БЛОК 1. Узлы.
    const size_t nodeCount = readNonNegative("количество узлов");
    newNodes.reserve(nodeCount);

    for (size_t i = 0; i < nodeCount; ++i) {
        const auto idRow = readRow(1, "ID узла");
        checkId(idRow[0], "узел");

        const uint32_t id = static_cast<uint32_t>(idRow[0]);

        if (!nodeIds.insert(id).second) {
            throw std::runtime_error(
                "Ошибка чтения сети: обнаружен повторяющийся ID узла."
            );
        }

        const auto coordinates = readRow(2, "координаты узла");

        if (coordinates[0] < std::numeric_limits<int>::min() ||
            coordinates[0] > std::numeric_limits<int>::max() ||
            coordinates[1] < std::numeric_limits<int>::min() ||
            coordinates[1] > std::numeric_limits<int>::max()) {
            throw std::runtime_error(
                "Ошибка чтения сети: координаты узла выходят за допустимый диапазон."
            );
        }

        const int x = static_cast<int>(coordinates[0]);
        const int y = static_cast<int>(coordinates[1]);

        const auto capacities = readRow(
            TRANSPORT_TYPES, "пропускная способность узла"
        );

        std::array<uint32_t, TRANSPORT_TYPES> inCapacity{};

        for (int j = 0; j < TRANSPORT_TYPES; ++j) {
            if (capacities[j] < 0 ||
                static_cast<unsigned long long>(capacities[j]) >
                    std::numeric_limits<uint32_t>::max()) {
                throw std::runtime_error(
                    "Ошибка чтения сети: недопустимая пропускная способность узла."
                );
            }

            inCapacity[j] = static_cast<uint32_t>(capacities[j]);
        }

        newNodes.emplace_back(id, x, y, inCapacity);
    }

    // БЛОК 2. Линии.
    const size_t lineCount = readNonNegative("количество линий");
    newLines.reserve(lineCount);

    for (size_t i = 0; i < lineCount; ++i) {
        const auto idRow = readRow(1, "ID линии");
        checkId(idRow[0], "линия");

        const uint32_t id = static_cast<uint32_t>(idRow[0]);

        if (!lineIds.insert(id).second) {
            throw std::runtime_error(
                "Ошибка чтения сети: обнаружен повторяющийся ID линии."
            );
        }

        const auto typeRow = readRow(1, "тип транспорта");

        if (typeRow[0] < 0 || typeRow[0] >= TRANSPORT_TYPES) {
            throw std::runtime_error(
                "Ошибка чтения сети: указан недопустимый тип транспорта."
            );
        }

        const int type = static_cast<int>(typeRow[0]);
        const size_t stopCount = readNonNegative("количество остановок");

        if (stopCount < 1) {
            throw std::runtime_error(
                "Ошибка чтения сети: строка " +
                std::to_string(lineNumber) +
                " - Линия не содержит узлов."
            );
        }

        const auto stops = readRow(stopCount, "маршрут линии");
        std::vector<uint32_t> route;
        route.reserve(stopCount);

        for (const auto stop : stops) {
            checkId(stop, "остановка");

            const uint32_t stopId = static_cast<uint32_t>(stop);

            if (!nodeIds.count(stopId)) {
                throw std::runtime_error(
                    "Ошибка чтения сети: маршрут ссылается на несуществующий узел."
                );
            }

            route.push_back(stopId);
        }

        TransportLine line;
        line.setId(id);
        line.setType(type);
        line.setRoute(route);

        newLines.push_back(line);
    }

    // После данных разрешены только пустые строки и пробельные символы.
    std::string remaining;

    while (std::getline(input, remaining)) {
        if (remaining.find_first_not_of(" \t\r\n") != std::string::npos) {
            throw std::runtime_error(
                "Ошибка чтения сети: после последней линии обнаружены лишние данные."
            );
        }
    }

    // Изменяем сеть только после успешной проверки всего файла.
    nodes.insert(nodes.end(), newNodes.begin(), newNodes.end());
    lines.insert(lines.end(), newLines.begin(), newLines.end());

    if (log) {
        show();
    }
}

void TransportNetwork::show() {
    std::cout << "Nodes:\n";
    for (auto node : nodes) {
        node.show();
    }

    std::cout << "Lines:\n";
    for (auto& line : lines) {
        line.show();
    }
}
