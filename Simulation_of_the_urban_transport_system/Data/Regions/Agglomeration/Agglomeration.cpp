//
// Created by mac on 18.09.2026.
//

#include "Agglomeration.h"

#include <fstream>
#include <iostream>
#include <array>
#include <sstream>
#include <string>
#include <vector>
#include <limits>
#include <stdexcept>
#include <unordered_set>



Agglomeration::Agglomeration(std::ifstream &input) {
   read(input);
}




void Agglomeration::read(std::ifstream& input, bool log) {
    if (!input.is_open()) {
        throw std::runtime_error(
            "Ошибка чтения карты агломерации: файл не открыт."
        );
    }

    std::size_t lineNumber = 0;

    // Читает строку и проверяет число значений в ней.
    auto readRow = [&](std::size_t expected,
                       const std::string& description) -> std::vector<long long> {
        std::string line;

        while (std::getline(input, line)) {
            ++lineNumber;

            // Пустые строки пропускаем, но их номера учитываем.
            if (line.find_first_not_of(" \t\r") != std::string::npos) {
                break;
            }
        }

        if (!input && line.find_first_not_of(" \t\r") == std::string::npos) {
            throw std::runtime_error(
                "Ошибка чтения карты агломерации: строка " +
                std::to_string(lineNumber + 1) +
                " — неожиданный конец файла при чтении поля \"" +
                description + "\"."
            );
        }

        std::istringstream row(line);
        std::vector<long long> values;
        long long value;

        while (row >> value) {
            values.push_back(value);
        }

        if (!row.eof()) {
            throw std::runtime_error(
                "Ошибка чтения карты агломерации: строка " +
                std::to_string(lineNumber) +
                " — поле \"" + description +
                "\" содержит некорректное число."
            );
        }

        if (values.size() != expected) {
            throw std::runtime_error(
                "Ошибка чтения карты агломерации: строка " +
                std::to_string(lineNumber) +
                " — поле \"" + description +
                "\" должно содержать " + std::to_string(expected) +
                " значений, получено " + std::to_string(values.size()) + "."
            );
        }

        return values;
    };

    // Читаем размеры сетки: x y.
    auto dimensions = readRow(2, "размер сетки");

    if (dimensions[0] <= 0 || dimensions[1] <= 0) {
        throw std::runtime_error(
            "Ошибка чтения карты агломерации: строка " +
            std::to_string(lineNumber) +
            " — размеры сетки должны быть положительными."
        );
    }

    if (dimensions[0] > std::numeric_limits<int>::max() ||
        dimensions[1] > std::numeric_limits<int>::max()) {
        throw std::runtime_error(
            "Ошибка чтения карты агломерации: строка " +
            std::to_string(lineNumber) +
            " — размеры сетки слишком велики."
        );
    }

    const int x = static_cast<int>(dimensions[0]);
    const int y = static_cast<int>(dimensions[1]);

    if (static_cast<unsigned long long>(x) >
        std::numeric_limits<std::size_t>::max() /
        static_cast<unsigned long long>(y)) {
        throw std::runtime_error(
            "Ошибка чтения карты агломерации: строка " +
            std::to_string(lineNumber) +
            " — размер сетки слишком велик."
        );
    }

    regionsCount = x * y;
    std::unordered_set<uint32_t> usedIds;

    regions.clear();
    regions.resize(y);

    for (int i = 0; i < y; ++i) {
        regions[i].resize(x);
    }

    // Читаем регионы: ID на одной строке,
    // вместимость каждого типа — на следующей.
    for (int j = 0; j < y; ++j) {
        for (int i = 0; i < x; ++i) {
            auto idRow = readRow(1, "ID региона");

            // Здесь оставь свои проверки ID без изменений.
            const uint32_t id = static_cast<uint32_t>(idRow[0]);

            if (!usedIds.insert(id).second) {
                throw std::runtime_error(
                    "Ошибка чтения карты агломерации: строка " +
                    std::to_string(lineNumber) +
                    " — обнаружен повторяющийся ID региона " +
                    std::to_string(id) + "."
                );
            }

            auto volumeRow = readRow(REGION_TYPES, "вместимость региона");

            std::array<uint32_t, REGION_TYPES> volumes{};

            for (int k = 0; k < REGION_TYPES; ++k) {
                if (volumeRow[k] < 0 ||
                    static_cast<unsigned long long>(volumeRow[k]) >
                        std::numeric_limits<uint32_t>::max()) {
                    throw std::runtime_error(
                        "Ошибка чтения карты агломерации: строка " +
                        std::to_string(lineNumber) +
                        " — вместимость выходит за допустимый диапазон."
                    );
                        }

                volumes[k] = static_cast<uint32_t>(volumeRow[k]);
            }

            Region region(id, volumes);
            regions[j][i] = region;
        }
    }

    // После карты не должно оставаться лишних непустых строк.
    std::string extraLine;

    while (std::getline(input, extraLine)) {
        ++lineNumber;

        if (extraLine.find_first_not_of(" \t\r") != std::string::npos) {
            throw std::runtime_error(
                "Ошибка чтения карты агломерации: строка " +
                std::to_string(lineNumber) +
                " — обнаружены лишние данные после карты."
            );
        }
    }
}

void Agglomeration::show() {
    if (regions.empty()) {
        throw "regions is empty";
    }

    int x, y;
    x = regions.size();
    y = regions[0].size();

    std::cout << x << " " << y << std::endl;

    for (int i = 0; i < regions.size(); i++) {
        for (int j = 0; j < regions[i].size(); j++) {
            regions[i][j].show();
        }
    }
}

uint32_t Agglomeration::getRegionsCols() const {
    return regions.empty() ? 0 : regions[0].size();
}

uint32_t Agglomeration::getRegionsRows() const {
    return regions.size();
}


Region Agglomeration::getRegionWithId(uint32_t regionId) const {
    const uint32_t cols = getRegionsCols();

    if (cols == 0 || regionId >= regionsCount) {
        throw std::out_of_range("Invalid region ID");
    }

    const uint32_t y = regionId / cols;
    const uint32_t x = regionId % cols;

    return regions[y][x];
}

int32_t Agglomeration::getRegionId(uint32_t x, uint32_t y) const {
    if (y >= getRegionsRows() || x >= getRegionsCols()) {
        throw std::out_of_range("Region coordinates out of bounds");
    }

    return regions[y][x].getId();
}

std::pair<uint32_t, uint32_t>
Agglomeration::getRegionPosition(uint32_t regionId) const {
    const uint32_t cols = getRegionsCols();

    if (cols == 0 || regionId >= regionsCount) {
        throw std::out_of_range("Invalid region ID");
    }

    const uint32_t x = regionId % cols;
    const uint32_t y = regionId / cols;

    return {x, y};
}





std::vector<uint32_t>
Agglomeration::getNeighborsId(uint32_t regionId) const {
    std::vector<uint32_t> neighbors;

    const auto [x, y] = getRegionPosition(regionId);

    if (x > 0) {
        neighbors.push_back(getRegionId(x - 1, y));
    }

    if (x + 1 < getRegionsCols()) {
        neighbors.push_back(getRegionId(x + 1, y));
    }

    if (y > 0) {
        neighbors.push_back(getRegionId(x, y - 1));
    }

    if (y + 1 < getRegionsRows()) {
        neighbors.push_back(getRegionId(x, y + 1));
    }

    return neighbors;
}

double Agglomeration::getDistance(uint32_t nodeFrom, uint32_t nodeTo) const {
    // позиция from
    auto a = this->getRegionPosition(nodeFrom);
    // позиция to
    auto b = this->getRegionPosition(nodeTo);

    double dx = static_cast<double>(a.first) - static_cast<double>(b.first);
    double dy = static_cast<double>(a.second) - static_cast<double>(b.second);

    double hyp = std::hypot(dx, dy);

    return hyp * getRegionSize();
}
