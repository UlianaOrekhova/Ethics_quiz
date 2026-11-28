// операции с файлом вопросов
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "config.h"

const int TEXT_SIZE = 400;
const int ANSWER_SIZE = 256;
const int HINT_SIZE = 240;
const int EXPLANATION_SIZE = 400;

struct Question {
    std::int32_t id;
    std::int32_t topic;
    std::int32_t difficulty;
    std::int32_t correct;
    char text[TEXT_SIZE];
    char answers[4][ANSWER_SIZE];
    char hint[HINT_SIZE];
    char explanation[EXPLANATION_SIZE];
};

struct QuestionStats {
    int count[TOPIC_COUNT + 1][DIFFICULTY_COUNT + 1];
};

bool setField(char* dest, std::size_t size, const std::string& value);

bool isQuestionValid(const Question& q);

void createEmptyQuestionFile(const std::string& fileName);
void createQuestionFile(const std::string& fileName, const std::vector<Question>& list);
void appendQuestion(const std::string& fileName, const Question& q);
bool findQuestionById(const std::string& fileName, int id, Question& found);
bool updateQuestion(const std::string& fileName, const Question& q);
bool deleteQuestionById(const std::string& fileName, int id);
int getNextQuestionId(const std::string& fileName);
long countQuestions(const std::string& fileName);

int scanQuestions(const std::string& fileName,
                  const std::function<bool(const Question&)>& condition,
                  const std::function<void(const Question&)>& action);

int createSelectionFile(const std::string& sourceName, const std::string& targetName,
                        int topic, int minDifficulty);

std::vector<Question> loadQuestions(const std::string& fileName);
QuestionStats collectStats(const std::string& fileName);
std::vector<std::string> listMissingSlots(const QuestionStats& stats);
