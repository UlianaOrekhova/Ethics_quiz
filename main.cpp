#include "config.h"
#include "console.h"
#include "default_questions.h"
#include "errors.h"
#include "fileio.h"
#include "menu.h"
#include "question.h"
#include <iostream>

void ensureQuestionFile() {
    if (!fileExists(QUESTIONS_FILE)) {
        createQuestionFile(QUESTIONS_FILE, makeDefaultQuestions());
        printInfo("Файл вопросов не найден: создан базовый набор.");
    }
}

int main() {
    setupConsole();
    try {
        showSplash();
        try {
            ensureQuestionFile();
        } catch (const FileError& e) {
            printError(e.what());
        }
        pauseEnter("Нажмите Enter, чтобы начать...");
        runApplication();
        std::cout << "\nДо свидания! Будьте этичны.\n";
    } catch (const InputClosedError&) {
        std::cout << "\nВвод завершён. Работа программы закончена.\n";
    } catch (const std::exception& e) {
        std::cerr << "Критическая ошибка: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
