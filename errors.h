// Классы исключений проекта
#pragma once
#include <stdexcept>
#include <string>

class FileError : public std::runtime_error {
public:
    explicit FileError(const std::string& message) : std::runtime_error(message) {}
};

class FormatError : public std::runtime_error {
public:
    explicit FormatError(const std::string& message) : std::runtime_error(message) {}
};

class CancelledError : public std::runtime_error {
public:
    CancelledError() : std::runtime_error("Операция отменена пользователем.") {}
};

class InputClosedError : public std::runtime_error {
public:
    InputClosedError() : std::runtime_error("Ввод закрыт.") {}
};
