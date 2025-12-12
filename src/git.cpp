#include "git.h"
#include <fstream>

repo::repo(const fs::path &project)
    : PROJECT_PATH_(project), GIT_PATH_(PROJECT_PATH_ / ".rifat"),
      OBJECT_PATH_(GIT_PATH_ / "objects"), REF_PATH_(GIT_PATH_ / "refs") {}

void repo::init(std::string_view author) const {
  for (const auto &e : fs::directory_iterator(PROJECT_PATH_)) {
    if (!fs::is_directory(e.path()))
      continue;
    if (e.path().filename() == ".rifat") {
      std::cout << ".rifat folder already created\n";
      return;
    }
  }

  fs::create_directory(GIT_PATH_);
  fs::create_directory(OBJECT_PATH_);
  fs::create_directory(REF_PATH_);
  commit("Initial Commit", author);
}

void repo::commit(std::string_view message, std::string_view author) const {
  const std::optional<Hex> tree_hex = write_directory(PROJECT_PATH_);
  const std::optional<SHA1_ID> head_hash = get_head_id();
  if (tree_hex.has_value()) {
    const auto &hex = tree_hex.value();

    std::stringstream sstrm;
    sstrm << "Tree: " << hex << std::endl;
    sstrm << "Author: " << author << std::endl;
    sstrm << "Message: " << message << std::endl;
    if (head_hash.has_value()) {
      const auto head_hex = git::to_hex(head_hash.value());
      sstrm << "Previous: " << head_hex << std::endl;
    }
    const std::string commit_text = sstrm.str();
    Data data(commit_text.begin(), commit_text.end());

    CompressedBinary compressed = git::compress_data(std::move(data));
    const SHA1_ID commit_hash = git::sha1_hash(std::span{compressed});
    if (!create_object_off_hex(git::to_hex(commit_hash), compressed,
                               REF_PATH_)) {
      std::cout << "Not committed: Nothing changed in this commit" << std::endl;
      return;
    }

    std::ofstream ofile(GIT_PATH_ / "HEAD");
    ofile.write(reinterpret_cast<char *>(compressed.data()), compressed.size());
    return;
  }
  std::cout << "Not committed: Nothing changed in this commit" << std::endl;
}

void repo::print_head() const {
  std::ifstream file(GIT_PATH_ / "HEAD", std::ios::binary | std::ios::ate);
  if (!file.is_open()) {
    std::cerr << "Error: Path doesn't exist";
    return;
  }
  const std::streamsize size = file.tellg();
  CompressedBinary data;

  file.seekg(0, std::ios::beg);
  data.resize(size);
  file.read(reinterpret_cast<char *>(data.data()), size);
  data = git::decompress_data(std::span{data});
  std::cout << std::string(data.begin(), data.end()) << std::endl;
}

bool repo::create_object_off_hex(std::string_view hex,
                                 const CompressedBinary &data,
                                 const fs::path &path) const {
  const fs::path object_folder = path / hex.substr(0, 2);
  const fs::path object_path = object_folder / hex.substr(2, hex.size() - 2);
  if (fs::exists(object_path)) {
    std::cout << "File already exists" << std::endl;
    return false;
  }

  fs::create_directory(object_folder);
  std::ofstream ofile(object_path);
  ofile.write(reinterpret_cast<const char *>(data.data()), data.size());
  return true;
}

std::optional<Hex> repo::write_directory(const fs::path &directory) const {
  bool changes_made = false;
  std::vector<Hex> ids;

  for (const auto &e : fs::directory_iterator(directory)) {
    const auto &path = e.path();
    const auto &name = path.filename();

    if (e.is_directory()) {
      if (name == ".rifat" || name == "build" || name == ".cache" ||
          name == ".sasha" || name == ".vscode")
        continue;

      const auto id = write_directory(path);
      if (id.has_value()) {
        ids.push_back(id.value());
      }
    } else {
      std::ifstream file(path, std::ios::ate);
      const std::streamsize size = file.tellg();
      Data data;

      file.seekg(0, std::ios::beg);
      data.resize(size);
      file.read(reinterpret_cast<char *>(data.data()), size);
      const std::string hex = git::to_hex(git::sha1_hash(std::span{data}));
      if (create_object_off_hex(hex, data, OBJECT_PATH_)) {
        changes_made = true;
        ids.push_back(std::move(hex));
      }

      // std::ifstream file(path, std::ios::binary | std::ios::ate);
      // const std::streamsize size = file.tellg();
      // CompressedBinary data;

      // file.seekg(0, std::ios::beg);
      // data.resize(size);
      // file.read(reinterpret_cast<char *>(data.data()), size);

      // const CompressedBinary compressed =
      // git::compress_data(std::move(data)); SHA1_ID hash =
      // git::sha1_hash(std::span{compressed}); bool changed_file =
      //     create_object_off_hash(hash, compressed, objects_path);
      // changes_made |= changed_file;
      // ids.push_back(std::move(hash));
    }
  }

  Data folder_binary;
  for (const auto &hex : ids) {
    const fs::path object_path =
        OBJECT_PATH_ / hex.substr(0, 2) / hex.substr(2, hex.size() - 2);

    for (const auto c : object_path.string())
      folder_binary.push_back(c);
  }

  // CompressedBinary compressed = git::compress_data(std::move(folder_binary));
  // const SHA1_ID folder_hash = git::sha1_hash(std::span{compressed});
  // changes_made |= create_object_off_hash(folder_hash, compressed,
  // objects_path); if (changes_made) {
  //   const auto hex = git::to_hex(folder_hash);
  //   const std::string str(hex.begin(), hex.end());
  //   std::cout << "Folder hash: " << str << std::endl;

  //   return std::make_optional(folder_hash);
  // }
  const SHA1_ID folder_hash = git::sha1_hash(std::span{folder_binary});
  if (!folder_binary.empty()) {
    const auto hex = git::to_hex(folder_hash);
    changes_made |= create_object_off_hex(hex, folder_binary, OBJECT_PATH_);
    if (changes_made) {
      const std::string str(hex.begin(), hex.end());
      std::cout << "Folder hash: " << str << std::endl;

      return std::make_optional(hex);
    }
  }
  return std::nullopt;
}

std::optional<SHA1_ID> repo::get_head_id() const {
  std::ifstream ifile(GIT_PATH_ / "HEAD", std::ios::binary | std::ios::ate);
  if (!ifile.is_open()) {
    return std::nullopt;
  }

  const std::streamsize size = ifile.tellg();
  ifile.seekg(0, std::ios::beg);

  Data data;
  data.resize(size);
  ifile.read(reinterpret_cast<char *>(data.data()), size);
  return std::make_optional(git::sha1_hash(std::span{data}));
}
