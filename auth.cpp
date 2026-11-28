// Учётные записи и проверка пароля
#include "auth.h"
#include "config.h"
#include "console.h"
#include "errors.h"
#include "fileio.h"
#include "sha256.h"
#include <cstring>
#include <iostream>
#include <random>

namespace {

const char* const USERS_MAGIC = "ETHUSR";
const int USER_SIZE = static_cast<int>(sizeof(UserRecord));
const int HASH_ROUNDS = 2000;
const int MAX_ATTEMPTS = 3;

std::string toLowerAscii(std::string text) {
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return text;
}

bool isValidLogin(const std::string& login) {
    if (login.size() < 3 || login.size() > 20) {
        return false;
    }
    for (char c : login) {
        bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        bool digit = c >= '0' && c <= '9';
        if (!letter && !digit && c != '_') {
            return false;
        }
    }
    return true;
}

bool isValidPassword(const std::string& password) {
    if (password.size() < 6 || password.size() > 32) {
        return false;
    }
    for (char c : password) {
        if (c < 33 || c > 126) {
            return false;
        }
    }
    return true;
}

void makeSalt(std::uint8_t salt[16]) {
    std::random_device device;
    for (int i = 0; i < 16; ++i) {
        salt[i] = static_cast<std::uint8_t>(device() & 0xFF);
    }
}

Hash256 computeHash(const std::string& password, const std::uint8_t salt[16]) {
    std::vector<std::uint8_t> data(salt, salt + 16);
    data.insert(data.end(), password.begin(), password.end());
    Hash256 hash = sha256(data);
    for (int i = 1; i < HASH_ROUNDS; ++i) {
        std::vector<std::uint8_t> next(hash.begin(), hash.end());
        next.insert(next.end(), salt, salt + 16);
        hash = sha256(next);
    }
    return hash;
}

bool hashesEqual(const Hash256& a, const std::uint8_t b[32]) {
    std::uint8_t diff = 0;
    for (int i = 0; i < 32; ++i) {
        diff |= static_cast<std::uint8_t>(a[i] ^ b[i]);
    }
    return diff == 0;
}

bool findUser(const std::string& login, UserRecord& found) {
    std::ifstream in = openForReading(USERS_FILE, USERS_MAGIC, USER_SIZE);
    UserRecord record;
    std::string wanted = toLowerAscii(login);
    while (in.read(reinterpret_cast<char*>(&record), sizeof(record))) {
        record.login[sizeof(record.login) - 1] = '\0';
        if (toLowerAscii(record.login) == wanted) {
            found = record;
            return true;
        }
    }
    return false;
}

void appendUser(const UserRecord& record) {
    if (!fileExists(USERS_FILE)) {
        std::ofstream created = openForWritingNew(USERS_FILE, USERS_MAGIC, USER_SIZE);
        created.close();
    } else {
        countRecordsInFile(USERS_FILE, USERS_MAGIC, USER_SIZE);  
    }
    std::ofstream out(USERS_FILE, std::ios::binary | std::ios::app);
    if (!out) {
        throw FileError("Не удалось открыть файл учётных записей для записи.");
    }
    out.write(reinterpret_cast<const char*>(&record), sizeof(record));
    out.close();
    if (!out) {
        throw FileError("Не удалось записать учётную запись.");
    }
}

}  // namespace

bool hasUsers() {
    if (!fileExists(USERS_FILE)) {
        return false;
    }
    return countRecordsInFile(USERS_FILE, USERS_MAGIC, USER_SIZE) > 0;
}

void registerUser() {
    bool makeAdmin = !hasUsers();
    if (makeAdmin) {
        printInfo("Первичная настройка: эта учётная запись станет администратором.");
    }

    std::string login;
    while (true) {
        login = trim(readLine("Логин (3-20 символов: латиница, цифры, _; «-» - отмена): "));
        if (login == "-") {
            throw CancelledError();
        }
        if (!isValidLogin(login)) {
            printError("Неверный логин: допустимы 3-20 символов (латиница, цифры, _).");
            continue;
        }
        UserRecord existing;
        if (fileExists(USERS_FILE) && findUser(login, existing)) {
            printError("Такой логин уже занят.");
            continue;
        }
        break;
    }

    std::string password;
    while (true) {
        password = readPassword("Пароль (6-32 символа, латиница/цифры/знаки без пробелов; «-» - отмена): ");
        if (password == "-") {
            throw CancelledError();
        }
        if (!isValidPassword(password)) {
            printError("Неверный пароль: нужно 6-32 символа ASCII без пробелов.");
            continue;
        }
        if (readPassword("Повторите пароль: ") != password) {
            printError("Пароли не совпадают.");
            continue;
        }
        break;
    }

    UserRecord record;
    std::memset(&record, 0, sizeof(record));
    std::strncpy(record.login, login.c_str(), sizeof(record.login) - 1);
    makeSalt(record.salt);
    Hash256 hash = computeHash(password, record.salt);
    std::memcpy(record.passwordHash, hash.data(), 32);
    record.isAdmin = makeAdmin ? 1 : 0;

    appendUser(record);
    printOk("Учётная запись «" + login + "» создана.");
}

bool loginUser(UserRecord& user) {
    for (int attempt = 1; attempt <= MAX_ATTEMPTS; ++attempt) {
        std::string login = trim(readLine("Логин («-» - назад): "));
        if (login == "-") {
            return false;
        }
        std::string password = readPassword("Пароль: ");

        UserRecord record;
        std::memset(&record, 0, sizeof(record));
        bool found = findUser(login, record);
        
        Hash256 hash = computeHash(password, record.salt);
        if (found && hashesEqual(hash, record.passwordHash)) {
            user = record;
            printOk("Вход выполнен. Добро пожаловать, " + std::string(user.login) + "!");
            return true;
        }
        
        printError("Неверный логин или пароль. Осталось попыток: " +
                   std::to_string(MAX_ATTEMPTS - attempt) + ".");
    }
    printError("Превышено число попыток. Доступ к данным закрыт.");
    return false;
}

void saveUser(const UserRecord& user) {
    std::fstream file(USERS_FILE, std::ios::in | std::ios::out | std::ios::binary);
    if (!file) {
        throw FileError("Не удалось открыть файл учётных записей.");
    }
    readAndCheckHeader(file, USERS_MAGIC, USER_SIZE, USERS_FILE);
    std::string wanted = toLowerAscii(user.login);
    UserRecord record;
    while (true) {
        std::streampos position = file.tellg();
        file.read(reinterpret_cast<char*>(&record), sizeof(record));
        if (file.gcount() != static_cast<std::streamsize>(sizeof(record))) {
            break;
        }
        record.login[sizeof(record.login) - 1] = '\0';
        if (toLowerAscii(record.login) == wanted) {
            file.clear();
            file.seekp(position);
            file.write(reinterpret_cast<const char*>(&user), sizeof(user));
            file.flush();
            if (!file) {
                throw FileError("Не удалось сохранить прогресс игрока.");
            }
            return;
        }
    }
    throw FileError("Учётная запись не найдена в файле.");
}

std::vector<UserRecord> loadAllUsers() {
    std::ifstream in = openForReading(USERS_FILE, USERS_MAGIC, USER_SIZE);
    std::vector<UserRecord> users;
    UserRecord record;
    while (in.read(reinterpret_cast<char*>(&record), sizeof(record))) {
        record.login[sizeof(record.login) - 1] = '\0';
        users.push_back(record);
    }
    return users;
}
