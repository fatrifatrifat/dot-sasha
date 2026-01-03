#pragma once
#include <array>
#include <expected>
#include <openssl/sha.h>
#include <span>
#include <string>
#include <vector>
#include <zlib.h>

using Byte = unsigned char;

namespace dotsasha::plumbing {

struct HashID {
  std::array<Byte, 20> hash_;
  std::string hex_;
};

struct Hasher {
  static HashID hashBytes(std::span<const Byte> bytes);

private:
  static std::string toHex(std::span<const Byte> bytes);
};

struct DataHandler {
  static std::expected<std::vector<Byte>, std::string>
  Compress(std::span<Byte> bytes);
  static std::expected<std::vector<Byte>, std::string>
  Decompress(std::span<Byte> bytes);
};

}; // namespace dotsasha::plumbing
