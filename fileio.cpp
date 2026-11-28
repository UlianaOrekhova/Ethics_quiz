// общие функции для работы с бинарными файлами
#include "fileio.h"
#include "errors.h"
#include <cstring>
#include <filesystem>

namespace fs = std::filesystem;

bool fileExists(const std::string& fileName) {
    std::error_code ec;
    return fs::exists(fileName, ec);
}

void writeHeader(std::ostream& out, const char* magic, int recordSize) {
    FileHeader header;
    std::memset(&header, 0, sizeof(header));
    std::strncpy(header.magic, magic, sizeof(header.magic) - 1);
    header.version = FILE_VERSION;
    header.recordSize = recordSize;
    out.write(reinterpret_cast<const char*>(&header), sizeof(header));
}

void readAndCheckHeader(std::istream& in, const char* magic, int recordSize, const std::string& fileName) {
    FileHeader header;
    in.read(reinterpret_cast<char*>(&header), sizeof(header));
    bool ok = static_cast<std::size_t>(in.gcount()) == sizeof(header);
    if (ok) {
        FileHeader expected;
        std::memset(&expected, 0, sizeof(expected));
        std::strncpy(expected.magic, magic, sizeof(expected.magic) - 1);
        ok = std::memcmp(header.magic, expected.magic, sizeof(header.magic)) == 0 &&
             header.version == FILE_VERSION && header.recordSize == recordSize;
    }
    if (!ok) {
        throw FormatError("Файл «" + fileName + "» имеет неверный формат или повреждён.");
    }
}

std::ifstream openForReading(const std::string& fileName, const char* magic, int recordSize) {
    std::ifstream in(fileName, std::ios::binary);
    if (!in) {
        throw FileError("Не удалось открыть файл «" + fileName +
                        "»: файл отсутствует или нет прав доступа.");
    }
    readAndCheckHeader(in, magic, recordSize, fileName);
    return in;
}

std::ofstream openForWritingNew(const std::string& fileName, const char* magic, int recordSize) {
    std::ofstream out(fileName, std::ios::binary | std::ios::trunc);
    if (!out) {
        throw FileError("Не удалось создать файл «" + fileName + "»: нет прав доступа к каталогу.");
    }
    writeHeader(out, magic, recordSize);
    if (!out) {
        throw FileError("Ошибка записи заголовка в файл «" + fileName + "».");
    }
    return out;
}

long countRecordsInFile(const std::string& fileName, const char* magic, int recordSize) {
    std::ifstream in = openForReading(fileName, magic, recordSize);
    in.seekg(0, std::ios::end);
    long long totalSize = in.tellg();
    long long dataSize = totalSize - static_cast<long long>(sizeof(FileHeader));
    if (dataSize < 0 || dataSize % recordSize != 0) {
        throw FormatError("Файл «" + fileName + "» повреждён: размер не соответствует формату записей.");
    }
    return static_cast<long>(dataSize / recordSize);
}

void replaceFile(const std::string& tempName, const std::string& realName) {
    try {
        fs::rename(tempName, realName);
    } catch (const fs::filesystem_error&) {
        try {
            fs::remove(realName);
            fs::rename(tempName, realName);
        } catch (const fs::filesystem_error&) {
            throw FileError("Не удалось заменить файл «" + realName + "» новой версией.");
        }
    }
}

void removeFileQuietly(const std::string& fileName) {
    std::error_code ec;
    fs::remove(fileName, ec);
}
