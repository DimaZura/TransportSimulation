cmake_minimum_required(VERSION 3.20)
project(Simulation_of_the_urban_transport_system)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 1. Собираем ядро симуляции в общую библиотеку (всё, кроме main.cpp и тестов)
add_library(sim_core STATIC
        Data/Regions/Region/Region.cpp
        Data/Regions/Agglomeration/Agglomeration.cpp
        Data/Transport/TransportNode/TransportNode.cpp
        Data/Transport/TransportEdge/TransportEdge.cpp
        Data/Transport/TransportNetwork/TransportNetwork.cpp
        Data/Transport/TransportLine/TransportLine.cpp
        Data/Agent/Agent.cpp
        Data/Agent/TransportPath/TransportPath.cpp
        Data/AgglomerationContext/AgglomerationContext.cpp
        Data/TransportStop/TransportStop.cpp
        Data/MinHeap/MinHeap.cpp
        Data/Logs/FraimLog/FraimLog.cpp
        Data/Logs/ResultLog/ResultLog.cpp
        Data/Logs/ModelData/ModelData.cpp
        Engine/Engine.cpp
        Engine/internal/DemandGenerator/DemandGenerator.cpp
        Engine/internal/PopulationInitializer/PopulationInitializer.cpp
        Engine/internal/Model/Model.cpp
        Engine/internal/PathFinder/PathFinder.cpp
        Engine/internal/TransportInitializer/TransportInitializer.cpp
        Engine/internal/TransportScheduleGenerator/TransportScheduleGenerator.cpp
        Engine/internal/PopulationScheduleGenerator/PopulationScheduleGenerator.cpp
        Engine/internal/PathTimeCalculator/PathTimeCalculator.cpp
)

# Делаем корень проекта доступным для #include во всех зависимых целях
target_include_directories(sim_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# 2. Основной исполняемый файл для запуска из TypeScript
add_executable(Simulation_of_the_urban_transport_system
        main.cpp
)
target_link_libraries(Simulation_of_the_urban_transport_system PRIVATE sim_core)

# 3. Отдельный исполняемый файл для юнит-тестов (использует ваш Tests/test_main.cpp)
add_executable(run_tests
        Tests/test_main.cpp
        Tests/RouteAndBoardingTests.cpp
        Tests/Tests.cpp
        Tests/AgentsTests/AgentsTests.cpp
)
target_link_libraries(run_tests PRIVATE sim_core)

# 4. Регистрация тестов в CTest
enable_testing()
add_test(NAME AllSimulationTests COMMAND run_tests)
set_tests_properties(AllSimulationTests PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
