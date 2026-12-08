//
// Created by mac on 07.10.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTPATH_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTPATH_H
#include <vector>

#include "global.h"


struct TransportPath {
    /// Индексы регионов
    std::vector<uint32_t> nodes;
    std::vector<int32_t> lineIds;
    std::vector<bool> directions;

    void show();
    /// Выполняет допостроение пути в обратную сторону (копируя текущий путь)
    void complementTheReturnHome();
    /// Выполняет сжатие пути
    /// Следующим образом:
    /// a  b  c  d  e  f  g
    ///  2  2  2  2  3  3
    ///  0  0  1  1  1  1
    ///  ===>
    ///  a  c  e  g
    ///   2  2  3
    ///   0  1  1
    /// Данное действие необходимо для корректного просчета станции выхода
    void compressPath();

    int32_t getLastNode() const;
};



#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TRANSPORTPATH_H
