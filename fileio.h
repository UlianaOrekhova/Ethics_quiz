// функции для работы с бинарными файлами
#pragma once
#include <cstdint>
#include <fstream>
#include <string>

struct FileHeader {
    char magic[8];
    std::int32_t version;
    std::int32_t recordSize;
};

const std::int32_t FILE_VERSION = 1;

bool fileExists(const std::string& fileName);

void writeHeader(std::ostream& out, const char* magic, int recordSize);
void readAndCheckHeader(std::istream& in, const char* magic, int recordSize, const std::string& fileName);

std::ifstream openForReading(const std::string& fileName, const char* magic, int recordSize);

std::ofstream openForWritingNew(const std::string& fileName, const char* magic, int recordSize);

long countRecordsInFile(const std::string& fileName, const char* magic, int recordSize);

void replaceFile(const std::string& tempName, const std::string& realName);
void removeFileQuietly(const std::string& fileName);
