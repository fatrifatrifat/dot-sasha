#pragma once
#include <array>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <openssl/sha.h>
#include <optional>
#include <span>
#include <sstream>
#include <string>
#include <vector>
#include <zlib.h>

using SHA1_ID = std::array<unsigned char, 20>;
using CompressedBinary = std::vector<unsigned char>;
using Data = std::vector<unsigned char>;

namespace git {
inline SHA1_ID sha1_hash(std::span<const unsigned char> data) {
  SHA1_ID out{};
  SHA1(data.data(), data.size(), out.data());
  return out;
}

inline CompressedBinary compress_data(Data &&data) {
  uLong compressedSize = compressBound(data.size());
  CompressedBinary out(compressedSize);

  const auto ret =
      compress(out.data(), &compressedSize, data.data(), data.size());
  if (ret == Z_MEM_ERROR) {
    std::cerr << "Not enough memory\n";
  } else if (ret == Z_BUF_ERROR) {
    std::cerr << "Not enough space inside the output buffer\n";
  }
  return out;
}

inline Data decompress_data(std::span<const unsigned char> data) {
  uLong compressedSize = compressBound(data.size());
  Data out(compressedSize);

  const auto ret =
      uncompress(out.data(), &compressedSize, data.data(), data.size());
  if (ret == Z_MEM_ERROR) {
    std::cerr << "Not enough memory\n";
  } else if (ret == Z_BUF_ERROR) {
    std::cerr << "Not enough space inside the output buffer\n";
  }
  return out;
}

inline std::optional<Data> decompress_file(const std::filesystem::path &path) {
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file.is_open()) {
    std::cout << "Error: Couldn't open file\n";
    return std::nullopt;
  }
  const uLong size = file.tellg();

  Data out;
  out.resize(size);
  file.seekg(0, std::ios::beg);
  file.read(reinterpret_cast<char *>(out.data()), size);

  return std::make_optional(decompress_data(std::span{out}));
}

template <size_t Size>
inline static std::string to_hex(const std::array<unsigned char, Size> &data) {
  std::ostringstream oss;
  oss << std::hex << std::setfill('0');

  for (unsigned char b : data)
    oss << std::setw(2) << static_cast<int>(b);

  return oss.str();
}

}; // namespace git
