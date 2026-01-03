#include <dot_sasha/dot_sasha.hpp>
#include <filesystem>
#include <fstream>
#include <print>
#include <vector>

using namespace dotsasha;
namespace fs = std::filesystem;
namespace p = plumbing;

int main() {
  fs::path curr = fs::current_path() / "src/app/main.cpp";
  std::println("Current: {}", curr.string());

  std::ifstream source_file(curr, std::ios::binary);
  if (!source_file.good()) {
    std::println("Couldn't open file");
    return 1;
  }

  auto length = std::filesystem::file_size(curr);
  std::vector<Byte> result(length);

  source_file.read(reinterpret_cast<char *>(result.data()),
                   static_cast<std::streamsize>(length));

  const auto bytes = p::DataHandler::Compress(std::span{result});
  if (!bytes) {
    std::println("{}", bytes.error());
    return 1;
  }

  const auto id = p::Hasher::hashBytes(bytes.value());
  std::println("{}, {}", id.hash_, id.hex_);
}
