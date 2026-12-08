//
// Created by mac on 10.11.2026.
//

#include "ResultLog.h"

#include "Data/Logs/ModelData/ModelData.h"


void ResultLog::show() {
}


#include <fstream>
#include <vector>
#include <algorithm>
#include <iostream>
#include <filesystem>

bool ResultLog::save(const std::string& fullFilePath) {
    namespace fs = std::filesystem;

    fs::path targetPath(fullFilePath);

    if (targetPath.empty()) {
        std::cerr << "[Ошибка] ResultLog::save: Передан пустой путь к файлу.\n";
        return false;
    }

    // 1. Извлекаем родительскую директорию и создаём её, если она ещё не существует
    fs::path dirPath = targetPath.parent_path();
    if (!dirPath.empty() && !fs::exists(dirPath)) {
        std::error_code ec;
        if (!fs::create_directories(dirPath, ec)) {
            std::cerr << "[Ошибка] ResultLog::save: Не удалось создать директорию "
                      << dirPath << " (" << ec.message() << ")\n";
            return false;
        }
    }

    // 2. Открываем файл на запись (std::ofstream сам создаст файл, если его нет в директории)
    std::ofstream outFile(targetPath, std::ios::out | std::ios::trunc);
    if (!outFile.is_open()) {
        std::cerr << "[Ошибка] ResultLog::save: Не удалось создать или открыть файл для записи: "
                  << targetPath << "\n";
        return false;
    }

    // 3. Собираем и сортируем все region_id
    std::vector<uint32_t> sortedRegionIds;
    sortedRegionIds.reserve(stopsWorkload.size());
    for (const auto& pair : stopsWorkload) {
        sortedRegionIds.push_back(pair.first);
    }
    std::sort(sortedRegionIds.begin(), sortedRegionIds.end());

    // 4. Записываем данные в требуемом формате
    for (uint32_t regionId : sortedRegionIds) {
        outFile << regionId << ":\n";

        const auto& points = stopsWorkload.at(regionId);
        for (const auto& point : points) {
            outFile << "   " << point.time << ": " << point.workout << "\n";
        }
    }

    outFile.close();
    return true;
}


