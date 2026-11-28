// хеш-функция SHA-256
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

using Hash256 = std::array<std::uint8_t, 32>;

Hash256 sha256(const std::vector<std::uint8_t>& data);
std::string hashToHex(const Hash256& hash);
