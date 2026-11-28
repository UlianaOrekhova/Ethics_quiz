#pragma once
#include <string>
#include <vector>

struct TheoryTopic {
    int id;
    std::string title;
    std::string text;
};

const std::vector<TheoryTopic>& getTheoryTopics();
std::string getTopicTitle(int topicId);
void showTheoryTopic(int topicId);
void theoryMenu();
