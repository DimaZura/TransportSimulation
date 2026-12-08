//
// Created by mac on 09.11.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TESTSRUNNER_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TESTSRUNNER_H
#include <vector>
#include <iostream>

// Объявляем палитру цветов в начале файла или перед циклом
const std::string RESET       = "\033[0m";
const std::string BOLD_YELLOW = "\033[1;33m";
const std::string BOLD_GREEN  = "\033[1;32m";
const std::string BOLD_RED    = "\033[1;31m";
const std::string GREEN       = "\033[32m";
const std::string RED         = "\033[31m";
const std::string GRAY        = "\033[90m";
const std::string BOLD_MAGENTA = "\033[1;35m";

const std::string ECHO_STYLE = "\033[2;90m";


inline const char* TEST_DIRECTION = "./Tests";
inline const char* DATA_DIRECTION = "./Tests/data";



// ПОЛНОСТЬЮ УНИВЕРСАЛЬНЫЙ ТЕСТЕР
// Func — это любой вызываемый объект (лямбда), который принимает один аргумент: int (номер теста)
template <typename Test, typename Func>
void runTests(const std::vector<Test>& tests, Func testMethod) {
    for (size_t i = 0; i < tests.size(); ++i) {
        const auto& test = tests[i];

        std::string testNumber =  BOLD_YELLOW + "Test № " + std::to_string(i) + ": " + RESET;

        try {
            testMethod(i, test);
            std::cout << testNumber;

            if (!test.isCorrect) {
                std::cout << BOLD_RED
                          << "КРИТИЧЕСКАЯ ОШИБКА: Некорректный тест не был пойман\n"
                          << RESET;
            } else {
                std::cout << BOLD_GREEN
                          << "OK: Тест пройден успешно\n"
                          << RESET;
            }

            std::cout << GRAY << "   Описание: "
                      << test.message << "\n\n" << RESET;
        }
        catch (const std::exception& e) {
            std::cout << testNumber;

            if (!test.isCorrect) {
                std::cout << BOLD_GREEN
                          << "OK: Некорректный тест был правильно пойман\n"
                          << RESET;
            } else {
                std::cout << BOLD_RED
                          << "ОШИБКА: Корректный тест завершился исключением\n"
                          << RESET;
            }

            std::cout << GRAY << "   Описание: "
                      << test.message << "\n"
                      << "   Исключение: " << e.what()
                      << "\n\n" << RESET;
        }
    }
}

#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_TESTSRUNNER_H
