#include "Engine/Engine.h"
#include "global.h"
#include "Tests/Tests.h"
#include "Tests/AgentsTests/AgentsTests.h"

// Агломерация
// 1 блок - карта агломирации              [VERSION 1]
// x y                     - размер сетки
// [id                     - индекс региона
// a b c d ...] * {x*y}    - число мест для каждого типа (жилье, работа ...)

// TransportScheduleGenerator
// Транспортная сеть
// 1 блок - список узлов                   [VERSION 1]
// n                       - количество узлов
// [id                     - id узла
// x y                     - координаты
// a b c ...] * {n}        - пропускная способность каждого типа транспорта
//
// 2 блок - список линий                [VERSION 3]
// n                       - число линий
// [id                     - id линии
// t                       - тип линии
// m                       - число остановок
// q w e ...] * {m}        - направленный маршрут линии {индексы остановок}


/// Создание релизного билда
/// mkdir -p build-release && cd build-release
/// cmake -DCMAKE_BUILD_TYPE=Release ..
/// cmake --build . --config Release -j

/// Сборка -
/// cd build-release
/// cmake --build build-release --config Release -j

/// Тестирование:
/// Компиляция -
/// cmake --build cmake-build-debug --target run_tests
/// короткий запуск
/// ctest --test-dir cmake-build-debug --output-on-failure
/// длинный запуск
/// ./cmake-build-debug/run_tests



int main(int argc, char* argv[]) {

    std::cout << "Агенты созданы" << std::endl;

    // Проверяем, что переданы все 3 обязательных параметра (плюс имя самой программы = 4)
    if (argc < 4) {
        std::cerr << "Использование: " << argv << " <agg_path> <network_path> <output_path>\n";
        return 1;
    }

    const char* aggPath = argv[1];
    const char* netPath = argv[2];
    const char* outPath = argv[3];


    try {
        Engine::StartConfig startConfig(netPath, aggPath);
        auto resultLog = Engine::start(startConfig);

        // Сохраняем результат (директория или полный путь к файлу)
        if (!resultLog.save(outPath)) {
            std::cerr << "Ошибка при сохранении результатов в: " << outPath << "\n";
            return 2;
        }

        std::cout << "SUCCESS\n"; // Маркер успешного завершения для TypeScript
        return 0;
    }
    catch (std::exception& e) {
        std::cerr << "CRITICAL_ERROR: " << e.what() << "\n";
        return 3;
    }

    AgentsTests::RunAllTests();
    RunTests();

}