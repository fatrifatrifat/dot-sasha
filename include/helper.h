#pragma once
#include <array>
#include <iomanip>
#include <iostream>
#include <openssl/sha.h>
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

inline CompressedBinary decompress_data(std::span<const unsigned char> data) {
  uLong compressedSize = compressBound(data.size());
  CompressedBinary out(compressedSize);

  const auto ret =
      uncompress(out.data(), &compressedSize, data.data(), data.size());
  if (ret == Z_MEM_ERROR) {
    std::cerr << "Not enough memory\n";
  } else if (ret == Z_BUF_ERROR) {
    std::cerr << "Not enough space inside the output buffer\n";
  }
  return out;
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
