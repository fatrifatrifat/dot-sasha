#pragma once
#include "helper.h"
#include <filesystem>
#include <optional>
#include <unordered_set>

namespace fs = std::filesystem;

using SHA1_ID = std::array<unsigned char, 20>;
using CompressedBinary = std::vector<unsigned char>;
using Data = std::vector<unsigned char>;
using Hex = std::string;

class repo {
private:
  fs::path get_path_from_hex(std::string_view hex, const fs::path& root) const;
  bool create_object_off_hex(std::string_view hex, const CompressedBinary &data,
                             const fs::path &path, bool do_exist_check = true) const;
  Hex write_directory(const fs::path &directory) const;
  std::optional<Hex> get_head_id() const;

public:
  repo(const fs::path &project);

  void init(std::string_view author) const;
  void commit(std::string_view message, std::string_view author) const;

  void print_head() const;

private:
  const fs::path PROJECT_PATH_;
  fs::path GIT_PATH_;
  fs::path OBJECT_PATH_;
  fs::path REF_PATH_;

  mutable std::unordered_set<std::string> to_ignore_;
};
