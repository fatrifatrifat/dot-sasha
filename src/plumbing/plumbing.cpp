#include <dot_sasha/plumbing/plumbing.hpp>
#include <iomanip>
#include <sstream>

namespace dotsasha::plumbing {

std::string Hasher::toHex(std::span<const Byte> bytes) {
  std::ostringstream oss;
  oss << std::hex << std::setfill('0');
  for (auto b : bytes) {
    oss << std::setw(2) << static_cast<int>(b);
  }

  return oss.str();
}

HashID Hasher::hashBytes(std::span<const Byte> bytes) {
  std::array<Byte, 20> output;
  SHA1(bytes.data(), bytes.size(), output.data());
  return HashID{output, toHex(output)};
}

std::expected<std::vector<Byte>, std::string>
DataHandler::Compress(std::span<Byte> bytes) {
  uLong outSize = compressBound(bytes.size());
  std::vector<Byte> out(outSize);

  const auto ret = compress(out.data(), &outSize, bytes.data(), bytes.size());
  if (ret == Z_MEM_ERROR) {
    return std::unexpected("Not enough memory");
  } else if (ret == Z_BUF_ERROR) {
    return std::unexpected("Not enough space inside the output buffer");
  }

  return out;
}

std::expected<std::vector<Byte>, std::string>
DataHandler::Decompress(std::span<Byte> bytes) {
  uLong outSize = compressBound(bytes.size());
  std::vector<Byte> out(outSize);

  const auto ret = uncompress(out.data(), &outSize, bytes.data(), bytes.size());
  if (ret == Z_MEM_ERROR) {
    return std::unexpected("Not enough memory");
  } else if (ret == Z_BUF_ERROR) {
    return std::unexpected("Not enough space inside the output buffer");
  }

  return out;
}

}; // namespace dotsasha::plumbing
