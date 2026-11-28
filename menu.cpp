// главное меню, таблица лидеров
#include "menu.h"
#include "auth.h"
#include "console.h"
#include "editor.h"
#include "errors.h"
#include "game.h"
#include "theory.h"
#include <algorithm>
#include <iostream>

namespace {

void showLeaderboard() {
    std::vector<UserRecord> users = loadAllUsers();
    std::sort(users.begin(), users.end(), [](const UserRecord& a, const UserRecord& b) {
        if (a.bestScore != b.bestScore) return a.bestScore > b.bestScore;
        return std::string(a.login) < std::string(b.login);
    });
    printHeader("ТАБЛИЦА ЛИДЕРОВ");
    std::cout << padRight("Место", 7) << padRight("Игрок", 22) << padRight("Лучшие очки", 14)
              << padRight("Игр", 6) << "Квиз\n";
    printLine();
    int place = 0;
    for (const UserRecord& u : users) {
        if (++place > 10) break;
        std::string quiz = u.quizUnlocked ? (u.quizBestPercent > 0 ? std::to_string(u.quizBestPercent) + "%" : "открыт") : "закрыт";
        std::cout << padRight(std::to_string(place), 7) << padRight(u.login, 22)
                  << padRight(formatNumber(u.bestScore), 14)
                  << padRight(std::to_string(u.gamesPlayed), 6) << quiz << "\n";
    }
}

bool mainMenu(UserRecord& user) {
    while (true) {
        clearScreen();
        printHeader("ГЛАВНОЕ МЕНЮ");
        std::cout << "Игрок: " << bold(user.login) << (user.isAdmin ? " (администратор)" : "")
                  << "  |  Рекорд: " << formatNumber(user.bestScore) << " очков\n\n";
        std::cout << "  1. Играть (теория + вопросы с подсказками)\n"
                  << "  2. Квиз" << (user.quizUnlocked ? "" : "  [закрыт: наберите максимум очков в игре]") << "\n"
                  << "  3. Справочник: теория\n"
                  << "  4. Таблица лидеров\n"
                  << "  5. Редактор базы вопросов" << (user.isAdmin ? "" : "  [только администратор]") << "\n"
                  << "  6. Сменить пользователя\n"
                  << "  0. Выход\n";
        int choice = readInt("Ваш выбор: ", 0, 6);
        if (choice == 0) return true;
        if (choice == 6) return false;

        clearScreen();
        try {
            switch (choice) {
                case 1: playGame(user); break;
                case 2: playQuiz(user); break;
                case 3: theoryMenu(); continue;
                case 4: showLeaderboard(); break;
                case 5:
                    if (!user.isAdmin) {
                        printError("Редактор доступен только администратору.");
                    } else {
                        editorMenu();
                        continue;
                    }
                    break;
                default: break;
            }
        } catch (const FileError& e) {
            printError(e.what());
            printInfo("Операция не выполнена.");
        } catch (const FormatError& e) {
            printError(e.what());
            printInfo("Операция не выполнена.");
        } catch (const CancelledError& e) {
            printInfo(e.what());
        }
        pauseEnter();
    }
}

}  // namespace

void showSplash() {
    clearScreen();
    std::cout << yellow("======================================================================") << "\n\n";
    std::cout << bold("            ЭТИКА В ИБ: ИГРА-ТРЕНАЖЁР") << "\n\n";
    std::cout << "   Геймифицированное обучение профессиональной этике\n"
                 "   специалистов по информационной безопасности\n\n";
    std::cout << "   Курсовая работа по дисциплине «Программирование»\n\n";
    std::cout << yellow("======================================================================") << "\n";
}

void runApplication() {
    try {
        if (!hasUsers()) {
            printInfo("Учётные записи не найдены. Создайте первую учётную запись.");
            registerUser();
            pauseEnter();
        }
    } catch (const CancelledError& e) {
        printInfo(e.what());
    } catch (const FileError& e) {
        printError(e.what());
    } catch (const FormatError& e) {
        printError(e.what());
    }

    while (true) {
        clearScreen();
        printHeader("ВХОД В СИСТЕМУ");
        std::cout << "  1. Войти\n  2. Зарегистрироваться\n  0. Выход из программы\n";
        int choice = readInt("Ваш выбор: ", 0, 2);
        if (choice == 0) {
            return;
        }
        try {
            if (choice == 2) {
                registerUser();
                pauseEnter();
            } else {
                UserRecord user;
                if (loginUser(user)) {
                    pauseEnter();
                    if (mainMenu(user)) {
                        return;
                    }
                } else {
                    pauseEnter();
                }
            }
        } catch (const CancelledError& e) {
            printInfo(e.what());
            pauseEnter();
        } catch (const FileError& e) {
            printError(e.what());
            pauseEnter();
        } catch (const FormatError& e) {
            printError(e.what());
            pauseEnter();
        }
    }
}
