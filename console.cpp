#include "console.h"
#include "errors.h"
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <termios.h>
#include <unistd.h>

namespace {

bool colorsEnabled = false;
const int SCREEN_WIDTH = 70;

std::string paint(const char* code, const std::string& text) {
    if (!colorsEnabled) {
        return text;
    }
    return std::string(code) + text + "\033[0m";
}

bool parseInt(const std::string& text, int& value) {
    if (text.empty()) {
        return false;
    }
    try {
        std::size_t pos = 0;
        value = std::stoi(text, &pos);
        return pos == text.size();
    } catch (const std::exception&) {
        return false;
    }
}

}  // namespace

void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (out != INVALID_HANDLE_VALUE && GetConsoleMode(out, &mode)) {
        colorsEnabled = SetConsoleMode(out, mode | 0x0004) != 0;
    }
#else
    colorsEnabled = isatty(STDOUT_FILENO) != 0;
#endif
}

void clearScreen() {
    if (colorsEnabled) {
        std::cout << "\033[2J\033[3J\033[H";
    } else std::cout << "\n";
}

void pauseEnter(const std::string& message) {
    readLine("\n" + message);
}

std::string red(const std::string& text)    { return paint("\033[31m", text); }
std::string green(const std::string& text)  { return paint("\033[32m", text); }
std::string yellow(const std::string& text) { return paint("\033[33m", text); }
std::string cyan(const std::string& text)   { return paint("\033[36m", text); }
std::string bold(const std::string& text)   { return paint("\033[1m", text); }

void printLine() {
    std::cout << std::string(SCREEN_WIDTH, '-') << "\n";
}

void printHeader(const std::string& title) {
    std::cout << yellow(std::string(SCREEN_WIDTH, '=')) << "\n";
    std::size_t length = utf8Length(title);
    std::size_t shift = length < SCREEN_WIDTH ? (SCREEN_WIDTH - length) / 2 : 0;
    std::cout << std::string(shift, ' ') << bold(title) << "\n";
    std::cout << yellow(std::string(SCREEN_WIDTH, '=')) << "\n";
}

void printError(const std::string& message) { std::cout << red("[!] " + message) << "\n"; }
void printOk(const std::string& message)    { std::cout << green("[OK] " + message) << "\n"; }
void printInfo(const std::string& message)  { std::cout << cyan("[i] " + message) << "\n"; }

std::string readLine(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw InputClosedError();
    }
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
        line.pop_back();
    }
    return line;
}

int readInt(const std::string& prompt, int minValue, int maxValue, bool allowCancel) {
    while (true) {
        std::string line = trim(readLine(prompt));
        if (allowCancel && line == "-") {
            throw CancelledError();
        }
        int value = 0;
        if (parseInt(line, value) && value >= minValue && value <= maxValue) {
            return value;
        }
        std::string message = "Введите целое число от " + std::to_string(minValue) + " до " +
                              std::to_string(maxValue);
        if (allowCancel) {
            message += " или «-» для отмены";
        }
        printError(message + ".");
    }
}

std::string readText(const std::string& prompt, std::size_t maxBytes, bool allowCancel) {
    while (true) {
        std::string line = trim(readLine(prompt));
        if (allowCancel && line == "-") {
            throw CancelledError();
        }
        if (line.empty()) {
            printError("Поле не может быть пустым.");
        } else if (line.size() > maxBytes) {
            printError("Слишком длинное значение: допустимо около " + std::to_string(maxBytes / 2) +
                       " символов.");
        } else {
            return line;
        }
    }
}

bool confirm(const std::string& question) {
    return readInt(question + " (1 - да, 0 - нет): ", 0, 1) == 1;
}

std::string readPassword(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string password;
    if (isatty(STDIN_FILENO)) {
        termios oldSettings;
        tcgetattr(STDIN_FILENO, &oldSettings);
        termios newSettings = oldSettings;
        newSettings.c_lflag &= ~static_cast<tcflag_t>(ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &newSettings);
        bool ok = static_cast<bool>(std::getline(std::cin, password));
        tcsetattr(STDIN_FILENO, TCSANOW, &oldSettings);
        std::cout << "\n";
        if (!ok) {
            throw InputClosedError();
        }
    } else {
        if (!std::getline(std::cin, password)) {
            throw InputClosedError();
        }
        std::cout << "\n";
    }
    while (!password.empty() && (password.back() == '\r' || password.back() == '\n')) {
        password.pop_back();
    }
    return password;
}

std::string trim(const std::string& text) {
    std::size_t begin = text.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return "";
    }
    std::size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(begin, end - begin + 1);
}

std::size_t utf8Length(const std::string& text) {
    std::size_t count = 0;
    for (unsigned char c : text) {
        if ((c & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

std::string utf8Cut(const std::string& text, std::size_t maxChars) {
    if (utf8Length(text) <= maxChars) {
        return text;
    }
    std::size_t keep = maxChars > 3 ? maxChars - 3 : 0;
    std::size_t chars = 0;
    std::size_t i = 0;
    while (i < text.size()) {
        if ((static_cast<unsigned char>(text[i]) & 0xC0) != 0x80) {
            if (chars == keep) {
                break;
            }
            ++chars;
        }
        ++i;
    }
    return text.substr(0, i) + "...";
}

std::string padRight(const std::string& text, std::size_t width) {
    std::size_t length = utf8Length(text);
    if (length >= width) {
        return text;
    }
    return text + std::string(width - length, ' ');
}

std::string toLowerUtf8(const std::string& text) {
    std::string result;
    for (std::size_t i = 0; i < text.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c < 0x80) {
            result += static_cast<char>(std::tolower(c));
        } else if (c == 0xD0 && i + 1 < text.size()) {
            unsigned char next = static_cast<unsigned char>(text[i + 1]);
            if (next >= 0x90 && next <= 0x9F) {
                result += static_cast<char>(0xD0);
                result += static_cast<char>(next + 0x20);
            } else if (next >= 0xA0 && next <= 0xAF) {
                result += static_cast<char>(0xD1);
                result += static_cast<char>(next - 0x20);
            } else if (next == 0x81) {
                result += static_cast<char>(0xD1);
                result += static_cast<char>(0x91);
            } else {
                result += static_cast<char>(c);
                result += static_cast<char>(next);
            }
            ++i;
        } else {
            result += static_cast<char>(c);
        }
    }
    return result;
}

std::vector<std::string> wrapText(const std::string& text, std::size_t width) {
    std::vector<std::string> lines;
    std::istringstream paragraphs(text);
    std::string paragraph;
    while (std::getline(paragraphs, paragraph, '\n')) {
        if (paragraph.empty()) {
            lines.push_back("");
            continue;
        }
        std::string indent = (paragraph.rfind("- ", 0) == 0) ? "  " : "";
        std::istringstream words(paragraph);
        std::string word;
        std::string current;
        while (words >> word) {
            if (current.empty()) {
                current = word;
            } else if (utf8Length(current) + 1 + utf8Length(word) <= width) {
                current += " " + word;
            } else {
                lines.push_back(current);
                current = indent + word;
            }
        }
        if (!current.empty()) {
            lines.push_back(current);
        }
    }
    return lines;
}

void printWrapped(const std::string& text, std::size_t width, const std::string& indent) {
    for (const std::string& line : wrapText(text, width)) {
        std::cout << indent << line << "\n";
    }
}

std::string formatNumber(long long value) {
    std::string digits = std::to_string(value < 0 ? -value : value);
    std::string result;
    int counter = 0;
    for (int i = static_cast<int>(digits.size()) - 1; i >= 0; --i) {
        result.insert(result.begin(), digits[i]);
        if (++counter % 3 == 0 && i > 0) {
            result.insert(result.begin(), ' ');
        }
    }
    return value < 0 ? "-" + result : result;
}
