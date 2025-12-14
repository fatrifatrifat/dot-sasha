#include "git.h"
#include <algorithm>
#include <fstream>
#include <functional>
#include <numeric>

repo::repo(const fs::path &project)
    : PROJECT_PATH_(project), GIT_PATH_(PROJECT_PATH_ / ".rifat"),
      OBJECT_PATH_(GIT_PATH_ / "objects"), REF_PATH_(GIT_PATH_ / "refs") {
  std::ifstream ignore_file(PROJECT_PATH_ / ".rifatignore");
  if (ignore_file.is_open()) {
    std::string buffer;
    while (std::getline(ignore_file, buffer)) {
      to_ignore_.insert(buffer);
    }
  }
}

void repo::init(std::string_view author) const {
  for (const auto &e : fs::directory_iterator(PROJECT_PATH_)) {
    if (!fs::is_directory(e.path()))
      continue;
    if (e.path().filename() == ".rifat") {
      std::cerr << ".rifat folder already created\n";
      return;
    }
  }

  fs::create_directory(GIT_PATH_);
  fs::create_directory(OBJECT_PATH_);
  fs::create_directory(REF_PATH_);
  commit("Initial Commit", author);
}

void repo::commit(std::string_view message, std::string_view author) const {
  const Hex tree_hex = write_directory(PROJECT_PATH_);
  const std::optional<Hex> head_hex = get_head_id();

  std::stringstream sstrm;
  sstrm << "Tree: " << tree_hex << std::endl;
  sstrm << "Author: " << author << std::endl;
  sstrm << "Message: " << message << std::endl;
  if (head_hex.has_value()) {
    sstrm << "Previous: " << head_hex.value() << std::endl;

    const std::optional<Data> data = git::decompress_file(GIT_PATH_ / "HEAD");
    if (data.has_value()) {
      const Hex last_tree(data->begin(), data->end());

      if (last_tree.find(tree_hex.c_str()) != std::string::npos) {
        std::cerr << "Not committed: Nothing changed in this commit"
                  << std::endl;
        return;
      }
    }
  }
  const std::string commit_text = sstrm.str();
  Data data(commit_text.begin(), commit_text.end());

  CompressedBinary compressed = git::compress_data(std::move(data));
  const Hex commit_hex = git::to_hex(git::sha1_hash(std::span{compressed}));

  create_object_off_hex(commit_hex, compressed, REF_PATH_, false);
  std::ofstream ofile(GIT_PATH_ / "HEAD");
  ofile.write(reinterpret_cast<char *>(compressed.data()), compressed.size());
}

void repo::print_head() const {
  const auto data = git::decompress_file(GIT_PATH_ / "HEAD");
  if (!data.has_value()) {
    return;
  }

  const Data &content = data.value();
  std::cout << std::string(content.begin(), content.end()) << std::endl;
}

bool repo::create_object_off_hex(std::string_view hex,
                                 const CompressedBinary &data,
                                 const fs::path &path,
                                 bool do_exist_check) const {
  const fs::path object_path = get_path_from_hex(hex, path);
  if (do_exist_check && fs::exists(object_path)) {
    std::cerr << "File already exists" << std::endl;
    return false;
  }

  fs::create_directory(object_path.parent_path());
  std::ofstream ofile(object_path);
  ofile.write(reinterpret_cast<const char *>(data.data()), data.size());
  return true;
}

Hex repo::write_directory(const fs::path &directory) const {
  std::vector<Hex> ids;

  for (const auto &e : fs::directory_iterator(directory)) {
    const auto &path = e.path();
    const auto &name = path.filename();

    if (e.is_directory()) {
      if (to_ignore_.find(name) != to_ignore_.end()) {
        continue;
      }

      const auto id = write_directory(path);
      ids.push_back(id);
    } else {
      std::ifstream file(path, std::ios::ate);
      const std::streamsize size = file.tellg();
      Data data;

      file.seekg(0, std::ios::beg);
      data.resize(size);
      file.read(reinterpret_cast<char *>(data.data()), size);
      const std::string hex = git::to_hex(git::sha1_hash(std::span{data}));
      create_object_off_hex(hex, git::compress_data(std::move(data)),
                            OBJECT_PATH_);
      ids.push_back(std::move(hex));
    }
  }

  Data folder_binary;
  const size_t bytes =
      std::transform_reduce(ids.begin(), ids.end(), size_t{0}, std::plus<>{},
                            [](const std::string &s) { return s.size(); });

  folder_binary.resize(bytes + ids.size());
  auto *out = folder_binary.data();
  for (const auto &hex : ids) {
    out = std::ranges::copy(hex, out).out;
    *out++ = static_cast<unsigned char>('\n');
  }

  const SHA1_ID folder_hash = git::sha1_hash(std::span{folder_binary});
  const auto hex = git::to_hex(folder_hash);
  if (create_object_off_hex(hex, git::compress_data(std::move(folder_binary)),
                            OBJECT_PATH_)) {
    const std::string str(hex.begin(), hex.end());
    std::cout << "Folder hash: " << str << std::endl;
  } else {
    std::cout << "Folder already exists\n";
  }

  return hex;
}

std::optional<Hex> repo::get_head_id() const {
  std::ifstream ifile(GIT_PATH_ / "HEAD", std::ios::binary | std::ios::ate);
  if (!ifile.is_open()) {
    return std::nullopt;
  }

  const std::streamsize size = ifile.tellg();
  ifile.seekg(0, std::ios::beg);

  Data data;
  data.resize(size);
  ifile.read(reinterpret_cast<char *>(data.data()), size);
  return std::make_optional(git::to_hex(git::sha1_hash(std::span{data})));
}

fs::path repo::get_path_from_hex(std::string_view hex,
                                 const fs::path &root) const {
  return root / hex.substr(0, 2) / hex.substr(2);
}
