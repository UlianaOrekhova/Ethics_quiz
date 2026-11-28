#include "game.h"
#include "config.h"
#include "console.h"
#include "errors.h"
#include "question.h"
#include "theory.h"
#include <algorithm>
#include <iostream>
#include <random>

namespace {

const int LADDER_STEPS = TOPIC_COUNT * DIFFICULTY_COUNT;

const uint64_t POINTS_LADDER[LADDER_STEPS] = {
    100, 200, 300, 500, 1000,
    2000, 4000, 8000, 16000, 32000,
    64000, 125000, 250000, 500000, 1000000
};
const uint64_t MAX_SCORE = POINTS_LADDER[LADDER_STEPS - 1];
const int SAFE_STEPS[2] = {5, 10};
struct Lifelines {
    bool fiftyFifty = true;
    bool mentor = true;
    bool audience = true;
    bool swap = true;
};

enum class AnswerResult { Correct, Wrong, TakePoints };

std::mt19937& randomEngine() {
    static std::mt19937 engine{std::random_device{}()};
    return engine;
}

int randomInt(int from, int to) {
    std::uniform_int_distribution<int> distribution(from, to);
    return distribution(randomEngine());
}

uint64_t scoreAfterSteps(int steps) {
    return steps <= 0 ? 0 : POINTS_LADDER[steps - 1];
}

uint64_t safeScore(int stepsDone) {
    uint64_t result = 0;
    for (int safeStep : SAFE_STEPS) {
        if (stepsDone >= safeStep) {
            result = POINTS_LADDER[safeStep - 1];
        }
    }
    return result;
}

int pickQuestionIndex(const std::vector<Question>& all, int topic, int difficulty,
                      const std::vector<int>& usedIds) {
    std::vector<int> candidates;
    for (std::size_t i = 0; i < all.size(); ++i) {
        bool used = std::find(usedIds.begin(), usedIds.end(), all[i].id) != usedIds.end();
        if (all[i].topic == topic && all[i].difficulty == difficulty && !used) {
            candidates.push_back(static_cast<int>(i));
        }
    }
    if (candidates.empty()) {
        return -1;
    }
    return candidates[randomInt(0, static_cast<int>(candidates.size()) - 1)];
}

void printAnswers(const Question& q, const bool removed[4]) {
    for (int i = 0; i < 4; ++i) {
        if (removed[i]) {
            std::cout << "  " << (i + 1) << ") ---\n";
            continue;
        }
        std::vector<std::string> lines = wrapText(q.answers[i], 62);
        for (std::size_t j = 0; j < lines.size(); ++j) {
            std::cout << (j == 0 ? "  " + std::to_string(i + 1) + ") " : std::string("     "))
                      << lines[j] << "\n";
        }
    }
}

void drawQuestionScreen(const Question& q, int step, uint64_t currentScore, const bool removed[4],
                        const Lifelines& lifelines, const std::vector<std::string>& notes,
                        const std::string& message) {
    clearScreen();
    printHeader("ИГРА: ВОПРОС " + std::to_string(step) + " ИЗ " + std::to_string(LADDER_STEPS));
    std::cout << "Тема " << q.topic << ": " << getTopicTitle(q.topic) << "\n";
    std::cout << "Сложность: " << q.difficulty << " из " << DIFFICULTY_COUNT
              << "  |  Стоимость вопроса: " << formatNumber(POINTS_LADDER[step - 1]) << " очков\n";
    std::cout << "Ваши очки: " << formatNumber(currentScore)
              << "  |  Несгораемая сумма: " << formatNumber(safeScore(step - 1)) << "\n";
    printLine();
    printWrapped(q.text, 66);
    std::cout << "\n";
    printAnswers(q, removed);
    printLine();
    std::cout << "Подсказки:  "
              << (lifelines.fiftyFifty ? "[5] 50/50  " : "[x] 50/50  ")
              << (lifelines.mentor ? "[6] Наставник  " : "[x] Наставник  ")
              << (lifelines.audience ? "[7] Помощь зала  " : "[x] Помощь зала  ")
              << (lifelines.swap ? "[8] Замена вопроса" : "[x] Замена вопроса") << "\n";
    std::cout << "Действия:   [1-4] выбрать ответ   [0] забрать очки и закончить\n";
    for (const std::string& note : notes) {
        std::cout << "\n";
        printWrapped(note, 66);
    }
    if (!message.empty()) {
        std::cout << "\n";
        printError(message);
    }
}

std::string makeAudienceReport(const Question& q, const bool removed[4]) {
    int base = 70 - (q.difficulty - 1) * 15;   // 70, 55, 40
    int correctShare = std::max(25, std::min(90, base + randomInt(-10, 10)));
    int remaining = 100 - correctShare;

    std::vector<int> wrong;
    for (int i = 0; i < 4; ++i) {
        if (i != q.correct && !removed[i]) {
            wrong.push_back(i);
        }
    }
    int votes[4] = {0, 0, 0, 0};
    votes[q.correct] = correctShare;
    int weightSum = 0;
    std::vector<int> weights;
    for (std::size_t i = 0; i < wrong.size(); ++i) {
        weights.push_back(randomInt(1, 10));
        weightSum += weights.back();
    }
    int given = 0;
    for (std::size_t i = 0; i < wrong.size(); ++i) {
        votes[wrong[i]] = remaining * weights[i] / weightSum;
        given += votes[wrong[i]];
    }
    votes[wrong[0]] += remaining - given;

    std::string report = "Помощь зала:";
    for (int i = 0; i < 4; ++i) {
        if (!removed[i]) {
            report += "  вариант " + std::to_string(i + 1) + " - " + std::to_string(votes[i]) + "%;";
        }
    }
    return report;
}

void revealAnswer(const Question& q, int chosen) {
    std::cout << "\n";
    if (chosen == q.correct) {
        std::cout << green("ВЕРНО!") << "\n";
    } else {
        std::cout << red("НЕВЕРНО.") << " Правильный ответ: " << (q.correct + 1) << ") "
                  << q.answers[q.correct] << "\n";
    }
    std::cout << "\n" << yellow("Пояснение: ");
    printWrapped(q.explanation, 66);
}

AnswerResult askQuestion(Question q, int step, const std::vector<Question>& all,
                         std::vector<int>& usedIds, Lifelines& lifelines, uint64_t currentScore) {
    bool removed[4] = {false, false, false, false};
    std::vector<std::string> notes;
    std::string message;

    while (true) {
        drawQuestionScreen(q, step, currentScore, removed, lifelines, notes, message);
        message.clear();
        int command = readInt("Ваш выбор: ", 0, 8);

        if (command >= 1 && command <= 4) {
            int chosen = command - 1;
            if (removed[chosen]) {
                message = "Этот вариант убран подсказкой 50/50.";
                continue;
            }
            if (!confirm("Вариант " + std::to_string(command) + " - ваш окончательный ответ?")) {
                continue;
            }
            revealAnswer(q, chosen);
            pauseEnter();
            return chosen == q.correct ? AnswerResult::Correct : AnswerResult::Wrong;
        }

        if (command == 0) {
            if (confirm("Забрать " + formatNumber(currentScore) + " очков и закончить игру?")) {
                return AnswerResult::TakePoints;
            }
            continue;
        }

        if (command == 5) {
            if (!lifelines.fiftyFifty) {
                message = "Подсказка 50/50 уже использована.";
                continue;
            }
            std::vector<int> wrong;
            for (int i = 0; i < 4; ++i) {
                if (i != q.correct && !removed[i]) {
                    wrong.push_back(i);
                }
            }
            std::shuffle(wrong.begin(), wrong.end(), randomEngine());
            removed[wrong[0]] = true;
            removed[wrong[1]] = true;
            lifelines.fiftyFifty = false;
            notes.push_back("50/50: два неверных варианта убраны.");
        } else if (command == 6) {
            if (!lifelines.mentor) {
                message = "Подсказка наставника уже использована.";
                continue;
            }
            lifelines.mentor = false;
            notes.push_back(std::string("Наставник подсказывает: ") + q.hint);
        } else if (command == 7) {
            if (!lifelines.audience) {
                message = "Помощь зала уже использована.";
                continue;
            }
            lifelines.audience = false;
            notes.push_back(makeAudienceReport(q, removed));
        } else if (command == 8) {
            if (!lifelines.swap) {
                message = "Замена вопроса уже использована.";
                continue;
            }
            int index = pickQuestionIndex(all, q.topic, q.difficulty, usedIds);
            if (index < 0) {
                message = "Запасного вопроса нет, подсказка не потрачена.";
                continue;
            }
            q = all[index];
            usedIds.push_back(q.id);
            for (int i = 0; i < 4; ++i) {
                removed[i] = false;
            }
            notes.clear();
            lifelines.swap = false;
            notes.push_back("Вопрос заменён на другой вопрос той же темы и сложности.");
        }
    }
}

void showRules() {
    clearScreen();
    printHeader("ИГРА: ПРАВИЛА");
    printWrapped(
        "Игра состоит из 5 тем. Сначала вы читаете теорию по теме, затем отвечаете на 3 вопроса "
        "возрастающей сложности. Всего 15 вопросов, у каждого 4 варианта ответа.\n\n"
        "За правильный ответ вы поднимаетесь по лестнице очков. Несгораемые суммы - после "
        "5-го вопроса (" + formatNumber(POINTS_LADDER[4]) + " очков) и 10-го (" +
        formatNumber(POINTS_LADDER[9]) + " очков). При неверном ответе вы сохраняете "
        "последнюю несгораемую сумму. В любой момент можно забрать набранные очки.\n\n"
        "Подсказки (каждая один раз за игру):\n"
        "- 50/50: убирает два неверных варианта;\n"
        "- Наставник: подсказка по теории (вместо звонка другу);\n"
        "- Помощь зала: голосование слушателей в процентах;\n"
        "- Замена вопроса: другой вопрос той же темы и сложности.\n\n"
        "Наберите максимум (" + formatNumber(MAX_SCORE) + " очков) - и откроется режим «Квиз»!", 68);
    std::cout << "\nЛестница очков: ";
    for (int i = 0; i < LADDER_STEPS; ++i) {
        std::cout << formatNumber(POINTS_LADDER[i]) << (i + 1 < LADDER_STEPS ? " > " : "\n");
    }
    std::cout << "\n";
}

}  // namespace

void playGame(UserRecord& user) {
    QuestionStats stats = collectStats(QUESTIONS_FILE);
    std::vector<std::string> missing = listMissingSlots(stats);
    if (!missing.empty()) {
        printError("Игра недоступна: в базе не хватает вопросов для:");
        for (const std::string& slot : missing) {
            std::cout << "  - " << slot << "\n";
        }
        printInfo("Добавьте вопросы в редакторе или восстановите базовый набор.");
        return;
    }
    std::vector<Question> all = loadQuestions(QUESTIONS_FILE);

    showRules();
    if (!confirm("Начать игру?")) {
        return;
    }

    Lifelines lifelines;
    std::vector<int> usedIds;
    int stepsDone = 0;
    uint64_t finalScore = 0;
    std::string finishText;
    bool gameOver = false;

    for (int topic = 1; topic <= TOPIC_COUNT && !gameOver; ++topic) {
        clearScreen();
        showTheoryTopic(topic);
        pauseEnter("Теорию прочитали? Нажмите Enter, чтобы перейти к вопросам...");

        for (int difficulty = 1; difficulty <= DIFFICULTY_COUNT; ++difficulty) {
            int index = pickQuestionIndex(all, topic, difficulty, usedIds);
            Question q = all[index]; 
            usedIds.push_back(q.id);

            AnswerResult result = askQuestion(q, stepsDone + 1, all, usedIds, lifelines,
                                              scoreAfterSteps(stepsDone));
            if (result == AnswerResult::Correct) {
                ++stepsDone;
            } else if (result == AnswerResult::Wrong) {
                finalScore = safeScore(stepsDone);
                finishText = "Игра окончена: неверный ответ. Вы сохраняете несгораемую сумму.";
                gameOver = true;
                break;
            } else {
                finalScore = scoreAfterSteps(stepsDone);
                finishText = "Вы забрали очки и завершили игру.";
                gameOver = true;
                break;
            }
        }
    }
    if (!gameOver) {
        finalScore = scoreAfterSteps(stepsDone);
        finishText = "ПОБЕДА! Вы ответили на все вопросы верно!";
    }

    clearScreen();
    printHeader("ИГРА ОКОНЧЕНА");
    std::cout << finishText << "\n";
    std::cout << "Правильных ответов: " << stepsDone << " из " << LADDER_STEPS << "\n";
    std::cout << "Итоговые очки: " << bold(formatNumber(finalScore)) << "\n";

    bool newlyUnlocked = false;
    user.gamesPlayed++;
    if (finalScore > user.bestScore) {
        user.bestScore = finalScore;
        std::cout << green("Новый личный рекорд!") << "\n";
    }
    if (finalScore >= MAX_SCORE && !user.quizUnlocked) {
        user.quizUnlocked = 1;
        newlyUnlocked = true;
    }
    try {
        saveUser(user);
    } catch (const FileError& e) {
        printError(std::string("Результат не сохранён: ") + e.what());
    }
    if (newlyUnlocked) {
        std::cout << "\n" << green("Набрано максимальное количество очков! Режим «Квиз» открыт.") << "\n";
    }
}

void playQuiz(UserRecord& user) {
    if (!user.quizUnlocked) {
        printError("Режим «Квиз» закрыт.");
        printInfo("Наберите максимум очков (" + formatNumber(MAX_SCORE) + ") в режиме «Играть».");
        return;
    }
    std::vector<Question> all = loadQuestions(QUESTIONS_FILE);
    if (all.empty()) {
        printInfo("В файле нет ни одного вопроса.");
        return;
    }
    std::shuffle(all.begin(), all.end(), randomEngine());

    clearScreen();
    printHeader("КВИЗ");
    printWrapped("Вам предстоит ответить на все вопросы базы (" + std::to_string(all.size()) +
                 "), включая те, что не разбирались в теории. Подсказок нет. "
                 "Ответ - цифра 1-4, 0 - завершить квиз досрочно.", 66);
    if (!confirm("\nНачать квиз?")) {
        return;
    }

    int correctCount = 0;
    int answered = 0;
    bool finishedEarly = false;

    for (std::size_t i = 0; i < all.size() && !finishedEarly; ++i) {
        const Question& q = all[i];
        bool noRemoved[4] = {false, false, false, false};
        while (true) {
            clearScreen();
            printHeader("КВИЗ: ВОПРОС " + std::to_string(i + 1) + " ИЗ " + std::to_string(all.size()));
            if (q.topic == 0) {
                std::cout << "Дополнительный вопрос (этой темы нет в теории)\n";
            } else {
                std::cout << "Тема " << q.topic << ": " << getTopicTitle(q.topic) << "\n";
            }
            std::cout << "Верных ответов: " << correctCount << " из " << answered << "\n";
            printLine();
            printWrapped(q.text, 66);
            std::cout << "\n";
            printAnswers(q, noRemoved);
            printLine();
            int command = readInt("Ответ (1-4) или 0 - завершить квиз: ", 0, 4);
            if (command == 0) {
                if (confirm("Завершить квиз досрочно? Результат не будет засчитан в рекорд")) {
                    finishedEarly = true;
                    break;
                }
                continue;
            }
            if (!confirm("Вариант " + std::to_string(command) + " - окончательный ответ?")) {
                continue;
            }
            revealAnswer(q, command - 1);
            ++answered;
            if (command - 1 == q.correct) {
                ++correctCount;
            }
            pauseEnter();
            break;
        }
    }

    clearScreen();
    printHeader("РЕЗУЛЬТАТ КВИЗА");
    if (answered == 0) {
        printInfo("Вы не ответили ни на один вопрос.");
        return;
    }
    int percent = correctCount * 100 / answered;
    std::cout << "Верных ответов: " << correctCount << " из " << answered
              << " (" << percent << "%)\n";
    std::string rank;
    if (percent >= 90)      rank = "Эксперт по этике ИБ";
    else if (percent >= 70) rank = "Профессионал";
    else if (percent >= 50) rank = "Практик";
    else                    rank = "Новичок: перечитайте теорию и попробуйте ещё раз";
    std::cout << "Ваш уровень: " << bold(rank) << "\n";

    if (!finishedEarly) {
        if (percent > user.quizBestPercent) {
            user.quizBestPercent = percent;
            std::cout << green("Новый рекорд в квизе!") << "\n";
        }
        try {
            saveUser(user);
        } catch (const FileError& e) {
            printError(std::string("Результат не сохранён: ") + e.what());
        }
    }
}
