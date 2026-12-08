//
// Created by mac on 14.11.2026.
//

// Tests/tests_main.cpp
#include <iostream>
#include "Tests.h"
#include "AgentsTests/AgentsTests.h"

int main() {
    try {
        std::cout << "Запуск модульных тестов симулятора...\n\n";

        RunTests();
        AgentsTests::RunAllTests();
        testRouteTimes();
        testMixedBoardingQueue();

        std::cout << "\nВсе тесты успешно пройдены!\n";
        return 0; // Код 0 - уведомляет CTest об успехе
    } catch (const std::exception& e) {
        std::cerr << "\nТесты упали с исключением: " << e.what() << "\n";
        return 1; // Любой код кроме 0 означает провал тестирования
    }
}
