#pragma once
#include <string>
#include <vector>

void setupConsole();
void clearScreen();
void pauseEnter(const std::string& message = "Нажмите Enter, чтобы продолжить...");

std::string red(const std::string& text);
std::string green(const std::string& text);
std::string yellow(const std::string& text);
std::string cyan(const std::string& text);
std::string bold(const std::string& text);

void printHeader(const std::string& title);
void printLine();
void printError(const std::string& message);
void printOk(const std::string& message);
void printInfo(const std::string& message);

std::string readLine(const std::string& prompt);
int readInt(const std::string& prompt, int minValue, int maxValue, bool allowCancel = false);
std::string readText(const std::string& prompt, std::size_t maxBytes, bool allowCancel = false);
bool confirm(const std::string& question);
std::string readPassword(const std::string& prompt);

std::string trim(const std::string& text);
std::size_t utf8Length(const std::string& text);
std::string utf8Cut(const std::string& text, std::size_t maxChars);
std::string padRight(const std::string& text, std::size_t width);
std::string toLowerUtf8(const std::string& text);
std::vector<std::string> wrapText(const std::string& text, std::size_t width);
void printWrapped(const std::string& text, std::size_t width, const std::string& indent = "");
std::string formatNumber(long long value);
