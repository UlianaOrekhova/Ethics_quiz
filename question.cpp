// операции с  файлом вопросов
#include "question.h"
#include "errors.h"
#include "fileio.h"
#include <cstring>

namespace {

const char* const QUESTION_MAGIC = "ETHQDAT";
const int QUESTION_SIZE = static_cast<int>(sizeof(Question));

bool readQuestion(std::ifstream& in, Question& q) {
    in.read(reinterpret_cast<char*>(&q), sizeof(Question));
    std::streamsize got = in.gcount();
    if (got == 0) {
        if (in.bad()) {
            throw FileError("Ошибка чтения файла вопросов.");
        }
        return false;
    }
    if (got != static_cast<std::streamsize>(sizeof(Question))) {
        throw FormatError("Файл вопросов повреждён: найдена неполная запись.");
    }
    return true;
}

void writeQuestion(std::ofstream& out, const Question& q) {
    out.write(reinterpret_cast<const char*>(&q), sizeof(Question));
    if (!out) {
        throw FileError("Ошибка записи в файл вопросов.");
    }
}

bool copyWithChange(const std::string& fileName, int id, const Question* replacement) {
    std::ifstream in = openForReading(fileName, QUESTION_MAGIC, QUESTION_SIZE);
    std::ofstream out = openForWritingNew(TEMP_FILE, QUESTION_MAGIC, QUESTION_SIZE);
    bool found = false;
    try {
        Question q;
        while (readQuestion(in, q)) {
            if (q.id == id) {
                found = true;
                if (replacement != nullptr) {
                    writeQuestion(out, *replacement);
                }
            } else {
                writeQuestion(out, q);
            }
        }
        out.close();
        if (!out) {
            throw FileError("Не удалось завершить запись временного файла.");
        }
    } catch (...) {
        in.close();
        out.close();
        removeFileQuietly(TEMP_FILE);
        throw;
    }
    in.close();
    if (!found) {
        removeFileQuietly(TEMP_FILE);
        return false;
    }
    replaceFile(TEMP_FILE, fileName);
    return true;
}

}  // namespace

bool setField(char* dest, std::size_t size, const std::string& value) {
    std::memset(dest, 0, size);
    if (value.size() >= size) {
        std::memcpy(dest, value.data(), size - 1);
        return false;
    }
    std::memcpy(dest, value.data(), value.size());
    return true;
}

bool isQuestionValid(const Question& q) {
    if (q.id <= 0 || q.topic < 0 || q.topic > TOPIC_COUNT) return false;
    if (q.difficulty < 1 || q.difficulty > DIFFICULTY_COUNT) return false;
    if (q.correct < 0 || q.correct > 3) return false;
    if (q.text[0] == '\0') return false;
    for (int i = 0; i < 4; ++i) {
        if (q.answers[i][0] == '\0') return false;
    }
    return true;
}

void createEmptyQuestionFile(const std::string& fileName) {
    std::ofstream out = openForWritingNew(fileName, QUESTION_MAGIC, QUESTION_SIZE);
    out.close();
    if (!out) {
        throw FileError("Не удалось создать файл «" + fileName + "».");
    }
}

void createQuestionFile(const std::string& fileName, const std::vector<Question>& list) {
    try {
        std::ofstream out = openForWritingNew(TEMP_FILE, QUESTION_MAGIC, QUESTION_SIZE);
        for (const Question& q : list) {
            writeQuestion(out, q);
        }
        out.close();
        if (!out) {
            throw FileError("Не удалось завершить запись файла «" + fileName + "».");
        }
    } catch (...) {
        removeFileQuietly(TEMP_FILE);
        throw;
    }
    replaceFile(TEMP_FILE, fileName);
}

void appendQuestion(const std::string& fileName, const Question& q) {
    if (!fileExists(fileName)) {
        createEmptyQuestionFile(fileName);
    } else {
        countRecordsInFile(fileName, QUESTION_MAGIC, QUESTION_SIZE);   // проверка формата
    }
    std::ofstream out(fileName, std::ios::binary | std::ios::app);
    if (!out) {
        throw FileError("Не удалось открыть файл «" + fileName + "» для записи.");
    }
    writeQuestion(out, q);
    out.close();
    if (!out) {
        throw FileError("Не удалось завершить запись в файл «" + fileName + "».");
    }
}

int scanQuestions(const std::string& fileName,
                  const std::function<bool(const Question&)>& condition,
                  const std::function<void(const Question&)>& action) {
    std::ifstream in = openForReading(fileName, QUESTION_MAGIC, QUESTION_SIZE);
    int matched = 0;
    Question q;
    while (readQuestion(in, q)) {
        if (condition(q)) {
            ++matched;
            action(q);
        }
    }
    return matched;
}

bool findQuestionById(const std::string& fileName, int id, Question& found) {
    return scanQuestions(fileName,
                         [id](const Question& q) { return q.id == id; },
                         [&found](const Question& q) { found = q; }) > 0;
}

bool updateQuestion(const std::string& fileName, const Question& q) {
    return copyWithChange(fileName, q.id, &q);
}

bool deleteQuestionById(const std::string& fileName, int id) {
    return copyWithChange(fileName, id, nullptr);
}

int getNextQuestionId(const std::string& fileName) {
    if (!fileExists(fileName)) {
        return 1;
    }
    int maxId = 0;
    scanQuestions(fileName,
                  [](const Question&) { return true; },
                  [&maxId](const Question& q) { if (q.id > maxId) maxId = q.id; });
    return maxId + 1;
}

long countQuestions(const std::string& fileName) {
    return countRecordsInFile(fileName, QUESTION_MAGIC, QUESTION_SIZE);
}

int createSelectionFile(const std::string& sourceName, const std::string& targetName,
                        int topic, int minDifficulty) {
    std::ofstream out = openForWritingNew(TEMP_FILE, QUESTION_MAGIC, QUESTION_SIZE);
    int saved = 0;
    try {
        saved = scanQuestions(
            sourceName,
            [topic, minDifficulty](const Question& q) {
                return q.topic == topic && q.difficulty >= minDifficulty;
            },
            [&out](const Question& q) { writeQuestion(out, q); });
        out.close();
        if (!out) {
            throw FileError("Не удалось завершить запись второго файла.");
        }
    } catch (...) {
        out.close();
        removeFileQuietly(TEMP_FILE);
        throw;
    }
    replaceFile(TEMP_FILE, targetName);
    return saved;
}

std::vector<Question> loadQuestions(const std::string& fileName) {
    std::vector<Question> list;
    scanQuestions(fileName,
                  [](const Question&) { return true; },
                  [&list](const Question& q) {
                      if (!isQuestionValid(q)) {
                          throw FormatError("В файле вопросов найдена повреждённая запись (ID " +
                                            std::to_string(q.id) + ").");
                      }
                      Question copy = q;
                      copy.text[TEXT_SIZE - 1] = '\0';
                      copy.hint[HINT_SIZE - 1] = '\0';
                      copy.explanation[EXPLANATION_SIZE - 1] = '\0';
                      for (int i = 0; i < 4; ++i) copy.answers[i][ANSWER_SIZE - 1] = '\0';
                      list.push_back(copy);
                  });
    return list;
}

QuestionStats collectStats(const std::string& fileName) {
    QuestionStats stats;
    std::memset(&stats, 0, sizeof(stats));
    scanQuestions(fileName,
                  [](const Question&) { return true; },
                  [&stats](const Question& q) {
                      if (q.topic >= 0 && q.topic <= TOPIC_COUNT &&
                          q.difficulty >= 1 && q.difficulty <= DIFFICULTY_COUNT) {
                          stats.count[q.topic][q.difficulty]++;
                      }
                  });
    return stats;
}

std::vector<std::string> listMissingSlots(const QuestionStats& stats) {
    std::vector<std::string> missing;
    for (int topic = 1; topic <= TOPIC_COUNT; ++topic) {
        for (int d = 1; d <= DIFFICULTY_COUNT; ++d) {
            if (stats.count[topic][d] == 0) {
                missing.push_back("тема " + std::to_string(topic) + ", сложность " + std::to_string(d));
            }
        }
    }
    return missing;
}
