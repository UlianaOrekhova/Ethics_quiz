// ввод, корректировка, поиск, сортировка вопросов, формирование и просмотр второго файла
#include "editor.h"
#include "config.h"
#include "console.h"
#include "default_questions.h"
#include "errors.h"
#include "fileio.h"
#include "question.h"
#include "theory.h"
#include <algorithm>
#include <cstring>
#include <iostream>

namespace {

const int PAGE_SIZE = 15;

void printTableHeader() {
    std::cout << padRight("ID", 5) << padRight("Тема", 6) << padRight("Сл.", 4)
              << padRight("Вопрос", 46) << "Верн.\n";
    printLine();
}

void printTableRow(const Question& q) {
    std::cout << padRight(std::to_string(q.id), 5)
              << padRight(q.topic == 0 ? "квиз" : std::to_string(q.topic), 6)
              << padRight(std::to_string(q.difficulty), 4)
              << padRight(utf8Cut(q.text, 44), 46) << (q.correct + 1) << "\n";
}

void printQuestionFull(const Question& q) {
    printLine();
    std::cout << bold("Вопрос ID " + std::to_string(q.id)) << "  |  тема: "
              << (q.topic == 0 ? std::string("0 (только квиз)") : std::to_string(q.topic))
              << "  |  сложность: " << q.difficulty << "\n";
    printWrapped(q.text, 66, "  ");
    for (int i = 0; i < 4; ++i) {
        std::cout << "  " << (i + 1) << ") " << q.answers[i] << (i == q.correct ? "   <- верный" : "") << "\n";
    }
    std::cout << "  Подсказка наставника: " << q.hint << "\n";
    std::cout << "  Пояснение: " << q.explanation << "\n";
}

void showFileAsTable(const std::string& fileName) {
    long total = countQuestions(fileName);
    if (total == 0) {
        printInfo("Файл «" + fileName + "» пуст: в нём нет ни одного вопроса.");
        return;
    }
    printTableHeader();
    int shown = 0;
    scanQuestions(fileName,
                  [](const Question&) { return true; },
                  [&shown](const Question& q) {
                      printTableRow(q);
                      if (++shown % PAGE_SIZE == 0) {
                          pauseEnter("Enter - показать следующие записи...");
                      }
                  });
    printInfo("Всего записей: " + std::to_string(total));
}

void setFieldOrThrow(char* dest, std::size_t size, const std::string& value) {
    if (!setField(dest, size, value)) {
        throw FormatError("Значение не помещается в поле.");
    }
}

Question inputQuestionFields() {
    Question q;
    std::memset(&q, 0, sizeof(q));
    std::cout << "Для отмены на любом шаге введите «-».\n";
    q.topic = readInt("Тема (0 - только для квиза, 1-" + std::to_string(TOPIC_COUNT) + " - тема теории): ",
                      0, TOPIC_COUNT, true);
    q.difficulty = readInt("Сложность (1 - лёгкий, 2 - средний, 3 - сложный): ", 1, DIFFICULTY_COUNT, true);
    setFieldOrThrow(q.text, sizeof(q.text), readText("Текст вопроса: ", sizeof(q.text) - 1, true));
    for (int i = 0; i < 4; ++i) {
        setFieldOrThrow(q.answers[i], sizeof(q.answers[i]),
                        readText("Вариант ответа " + std::to_string(i + 1) + ": ", sizeof(q.answers[i]) - 1, true));
    }
    q.correct = readInt("Номер верного ответа (1-4): ", 1, 4, true) - 1;
    setFieldOrThrow(q.hint, sizeof(q.hint), readText("Подсказка наставника (без прямого ответа): ", sizeof(q.hint) - 1, true));
    setFieldOrThrow(q.explanation, sizeof(q.explanation),
                    readText("Пояснение к верному ответу: ", sizeof(q.explanation) - 1, true));
    return q;
}

void changeField(Question& q, int field) {
    switch (field) {
        case 1: q.topic = readInt("Новая тема (0-" + std::to_string(TOPIC_COUNT) + "): ", 0, TOPIC_COUNT, true); break;
        case 2: q.difficulty = readInt("Новая сложность (1-3): ", 1, DIFFICULTY_COUNT, true); break;
        case 3: setFieldOrThrow(q.text, sizeof(q.text), readText("Новый текст вопроса: ", sizeof(q.text) - 1, true)); break;
        case 4: case 5: case 6: case 7: {
            int i = field - 4;
            setFieldOrThrow(q.answers[i], sizeof(q.answers[i]),
                            readText("Новый вариант ответа " + std::to_string(i + 1) + ": ", sizeof(q.answers[i]) - 1, true));
            break;
        }
        case 8: q.correct = readInt("Номер верного ответа (1-4): ", 1, 4, true) - 1; break;
        case 9: setFieldOrThrow(q.hint, sizeof(q.hint), readText("Новая подсказка: ", sizeof(q.hint) - 1, true)); break;
        case 10: setFieldOrThrow(q.explanation, sizeof(q.explanation), readText("Новое пояснение: ", sizeof(q.explanation) - 1, true)); break;
        default: break;
    }
}

void handleCreateFile() {
    if (fileExists(QUESTIONS_FILE)) {
        printError("Файл вопросов уже существует. Создание нового файла сотрёт все текущие вопросы!");
        if (!confirm("Создать новый пустой файл?")) {
            printInfo("Операция отменена. Файл не изменён.");
            return;
        }
    }
    createEmptyQuestionFile(QUESTIONS_FILE);
    int added = 0;
    while (confirm("Ввести вопрос с клавиатуры?")) {
        try {
            Question q = inputQuestionFields();
            q.id = getNextQuestionId(QUESTIONS_FILE);
            appendQuestion(QUESTIONS_FILE, q);
            ++added;
            printOk("Вопрос записан в файл (ID " + std::to_string(q.id) + ").");
        } catch (const CancelledError& e) {
            printInfo(e.what());
        }
    }
    printOk("Файл «" + std::string(QUESTIONS_FILE) + "» создан. Записано вопросов: " + std::to_string(added) + ".");
}

void handleRestoreDefault() {
    printInfo("Будет создан базовый набор вопросов. Текущее содержимое файла будет заменено.");
    if (!confirm("Восстановить базовый набор?")) {
        printInfo("Операция отменена. Файл не изменён.");
        return;
    }
    std::vector<Question> list = makeDefaultQuestions();
    createQuestionFile(QUESTIONS_FILE, list);
    printOk("Базовый набор восстановлен. Вопросов: " + std::to_string(list.size()) + ".");
}

void handleView() {
    showFileAsTable(QUESTIONS_FILE);
}

void handleAdd() {
    try {
        Question q = inputQuestionFields();
        q.id = getNextQuestionId(QUESTIONS_FILE);
        printQuestionFull(q);
        if (!confirm("Сохранить вопрос?")) {
            printInfo("Операция отменена. Файл не изменён.");
            return;
        }
        appendQuestion(QUESTIONS_FILE, q);
        printOk("Вопрос добавлен, ID = " + std::to_string(q.id) + ".");
    } catch (const CancelledError& e) {
        printInfo(std::string(e.what()) + " Файл не изменён.");
    }
}

void handleEdit() {
    int id = readInt("ID изменяемого вопроса («-» - отмена): ", 1, 2000000000, true);
    Question original;
    if (!findQuestionById(QUESTIONS_FILE, id, original)) {
        printError("Вопрос с ID " + std::to_string(id) + " не найден.");
        return;
    }
    printQuestionFull(original);
    Question edited = original;
    bool changed = false;
    while (true) {
        std::cout << "\nПоле: 1-тема 2-сложность 3-текст 4..7-варианты ответа 8-верный номер "
                     "9-подсказка 10-пояснение 0-закончить\n";
        int field = readInt("Какое поле изменить: ", 0, 10);
        if (field == 0) {
            break;
        }
        try {
            changeField(edited, field);
            changed = true;
        } catch (const CancelledError&) {
            printInfo("Поле не изменено.");
        }
    }
    if (!changed) {
        printInfo("Изменений нет. Файл не изменён.");
        return;
    }
    printQuestionFull(edited);
    if (!confirm("Сохранить изменения?")) {
        printInfo("Изменение отменено. Файл не изменён.");
        return;
    }
    if (updateQuestion(QUESTIONS_FILE, edited)) {
        printOk("Вопрос ID " + std::to_string(id) + " изменён. Остальные записи сохранены.");
    } else {
        printError("Не удалось изменить запись: она исчезла из файла.");
    }
}

void handleDelete() {
    int id = readInt("ID удаляемого вопроса («-» - отмена): ", 1, 2000000000, true);
    Question q;
    if (!findQuestionById(QUESTIONS_FILE, id, q)) {
        printError("Вопрос с ID " + std::to_string(id) + " не найден.");
        return;
    }
    printQuestionFull(q);
    if (!confirm("Удалить этот вопрос?")) {
        printInfo("Удаление отменено. Файл не изменён.");
        return;
    }
    if (deleteQuestionById(QUESTIONS_FILE, id)) {
        printOk("Вопрос ID " + std::to_string(id) + " удалён. Остальные записи сохранены.");
    } else {
        printError("Не удалось удалить запись: она исчезла из файла.");
    }
}

void handleSearch() {
    std::cout << "Поиск: 1 - по ID, 2 - по слову или фразе в тексте вопроса, 0 - отмена\n";
    int mode = readInt("Способ поиска: ", 0, 2);
    if (mode == 0) {
        return;
    }
    if (mode == 1) {
        int id = readInt("ID вопроса: ", 1, 2000000000);
        Question q;
        if (findQuestionById(QUESTIONS_FILE, id, q)) {
            printQuestionFull(q);
        } else {
            printInfo("Совпадений не найдено.");
        }
        return;
    }
    std::string key = toLowerUtf8(readText("Слово или фраза для поиска: ", 100));
    int found = scanQuestions(QUESTIONS_FILE,
                              [&key](const Question& q) {
                                  return toLowerUtf8(q.text).find(key) != std::string::npos;
                              },
                              [](const Question& q) { printQuestionFull(q); });
    if (found == 0) {
        printInfo("Совпадений не найдено.");
    } else {
        printInfo("Найдено вопросов: " + std::to_string(found));
    }
}

void handleSort() {
    std::cout << "Поле сортировки: 1 - ID, 2 - тема, 3 - сложность, 4 - текст вопроса (по алфавиту)\n";
    int field = readInt("Поле: ", 1, 4);
    std::cout << "Направление: 1 - по возрастанию, 2 - по убыванию\n";
    int direction = readInt("Направление: ", 1, 2);

    std::vector<Question> list = loadQuestions(QUESTIONS_FILE);
    if (list.empty()) {
        printInfo("Файл пуст: сортировать нечего.");
        return;
    }
    std::sort(list.begin(), list.end(), [field, direction](const Question& a, const Question& b) {
        int cmp = 0;
        if (field == 1) cmp = a.id - b.id;
        else if (field == 2) cmp = a.topic - b.topic;
        else if (field == 3) cmp = a.difficulty - b.difficulty;
        else cmp = toLowerUtf8(a.text).compare(toLowerUtf8(b.text));
        if (cmp == 0) cmp = a.id - b.id;
        return direction == 1 ? cmp < 0 : cmp > 0;
    });
    printTableHeader();
    int shown = 0;
    for (const Question& q : list) {
        printTableRow(q);
        if (++shown % PAGE_SIZE == 0 && shown < static_cast<int>(list.size())) {
            pauseEnter("Enter - показать следующие записи...");
        }
    }
    printInfo("Файл вопросов не изменён (показан отсортированный вид).");
}

void handleFilter() {
    std::cout << "Условие: 1 - тема равна, 2 - сложность равна, 3 - только вопросы вне теории (квиз)\n";
    int mode = readInt("Условие: ", 1, 3);
    int value = 0;
    if (mode == 1) value = readInt("Номер темы (1-" + std::to_string(TOPIC_COUNT) + "): ", 1, TOPIC_COUNT);
    if (mode == 2) value = readInt("Сложность (1-3): ", 1, DIFFICULTY_COUNT);

    bool headerPrinted = false;
    int found = scanQuestions(QUESTIONS_FILE,
                              [mode, value](const Question& q) {
                                  if (mode == 1) return q.topic == value;
                                  if (mode == 2) return q.difficulty == value;
                                  return q.topic == 0;
                              },
                              [&headerPrinted](const Question& q) {
                                  if (!headerPrinted) {
                                      printTableHeader();
                                      headerPrinted = true;
                                  }
                                  printTableRow(q);
                              });
    if (found == 0) {
        printInfo("Записей, удовлетворяющих условию, нет.");
    } else {
        printInfo("Найдено записей: " + std::to_string(found));
    }
}

void handleMakeSelection() {
    std::cout << "Во второй файл попадут вопросы выбранной темы со сложностью не ниже заданной.\n";
    int topic = readInt("Тема (0 - вопросы только для квиза, 1-" + std::to_string(TOPIC_COUNT) + "): ", 0, TOPIC_COUNT);
    int minDifficulty = readInt("Минимальная сложность (1-3): ", 1, DIFFICULTY_COUNT);
    int saved = createSelectionFile(QUESTIONS_FILE, SELECTION_FILE, topic, minDifficulty);
    if (saved == 0) {
        printInfo("Подходящих вопросов нет: второй файл создан пустым.");
    } else {
        printOk("Второй файл «" + std::string(SELECTION_FILE) + "» сформирован. Отобрано вопросов: " +
                std::to_string(saved) + ". Исходный файл не изменён.");
    }
}

void handleViewSelection() {
    if (!fileExists(SELECTION_FILE)) {
        printError("Второй файл ещё не сформирован (пункт 10).");
        return;
    }
    showFileAsTable(SELECTION_FILE);
}

void handleAnalysis() {
    QuestionStats stats = collectStats(QUESTIONS_FILE);
    std::cout << padRight("Тема", 52) << padRight("Лёг.", 6) << padRight("Сред.", 6)
              << padRight("Сл.", 5) << "Всего\n";
    printLine();
    int grand = 0;
    for (int topic = 0; topic <= TOPIC_COUNT; ++topic) {
        int sum = 0;
        for (int d = 1; d <= DIFFICULTY_COUNT; ++d) sum += stats.count[topic][d];
        grand += sum;
        std::string name = (topic == 0 ? std::string("0. Вне теории (только квиз)")
                                       : std::to_string(topic) + ". " + getTopicTitle(topic));
        std::cout << padRight(utf8Cut(name, 50), 52);
        for (int d = 1; d <= DIFFICULTY_COUNT; ++d) {
            std::cout << padRight(std::to_string(stats.count[topic][d]), d == 3 ? 5 : 6);
        }
        std::cout << sum << "\n";
    }
    printLine();
    std::cout << "Всего вопросов в базе: " << grand << "\n";

    std::vector<std::string> missing = listMissingSlots(stats);
    if (missing.empty()) {
        printOk("Режим «Играть» доступен: есть вопросы для всех тем и уровней сложности.");
    } else {
        printError("Режим «Играть» недоступен. Не хватает вопросов для:");
        for (const std::string& slot : missing) {
            std::cout << "  - " << slot << "\n";
        }
    }
    int withoutSpare = 0;
    for (int topic = 1; topic <= TOPIC_COUNT; ++topic) {
        for (int d = 1; d <= DIFFICULTY_COUNT; ++d) {
            if (stats.count[topic][d] == 1) ++withoutSpare;
        }
    }
    if (withoutSpare > 0) {
        printInfo("Для " + std::to_string(withoutSpare) +
                  " пар «тема-сложность» нет запасного вопроса (подсказка «Замена» не сработает).");
    }
}

}  // namespace

void editorMenu() {
    while (true) {
        clearScreen();
        printHeader("РЕДАКТОР БАЗЫ ВОПРОСОВ");
        std::cout << "  1. Создать новый файл вопросов (ввод с клавиатуры)\n"
                     "  2. Восстановить базовый набор вопросов\n"
                     "  3. Просмотреть все вопросы\n"
                     "  4. Добавить вопрос\n"
                     "  5. Изменить вопрос\n"
                     "  6. Удалить вопрос\n"
                     "  7. Поиск вопроса\n"
                     "  8. Сортировка (просмотр)\n"
                     "  9. Фильтрация\n"
                     " 10. Сформировать второй файл (отбор вопросов)\n"
                     " 11. Просмотреть второй файл\n"
                     " 12. Анализ базы вопросов\n"
                     "  0. Назад\n";
        int choice = readInt("Ваш выбор: ", 0, 12);
        if (choice == 0) {
            return;
        }
        clearScreen();
        try {
            switch (choice) {
                case 1: handleCreateFile(); break;
                case 2: handleRestoreDefault(); break;
                case 3: handleView(); break;
                case 4: handleAdd(); break;
                case 5: handleEdit(); break;
                case 6: handleDelete(); break;
                case 7: handleSearch(); break;
                case 8: handleSort(); break;
                case 9: handleFilter(); break;
                case 10: handleMakeSelection(); break;
                case 11: handleViewSelection(); break;
                case 12: handleAnalysis(); break;
                default: break;
            }
        } catch (const CancelledError& e) {
            printInfo(e.what());
        } catch (const FileError& e) {
            printError(e.what());
            printInfo("Операция не выполнена. Создайте файл (пункт 1) или восстановите базовый набор (пункт 2).");
        } catch (const FormatError& e) {
            printError(e.what());
            printInfo("Операция не выполнена. Файл не изменён.");
        }
        pauseEnter();
    }
}
