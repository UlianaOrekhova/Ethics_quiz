// регистрация, вход по паролю, прогресс игрока
#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct UserRecord {
    char login[32];
    std::uint8_t salt[16];
    std::uint8_t passwordHash[32];
    std::int32_t isAdmin;          // 1 - администратор
    std::int32_t gamesPlayed;
    std::int32_t quizUnlocked;     // 1 - квиз открыт
    std::int32_t quizBestPercent;  
    std::int64_t bestScore;
};

bool hasUsers();  
void registerUser();
bool loginUser(UserRecord& user);
void saveUser(const UserRecord& user);
std::vector<UserRecord> loadAllUsers();
