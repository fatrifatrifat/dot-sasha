#include "git.h"
#include <fstream>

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
  const Hex tree_hex = write_directory(PROJECT_PATH_);
  const std::optional<Hex> head_hex = get_head_id();

  std::stringstream sstrm;
  sstrm << "Tree: " << tree_hex << std::endl;
  sstrm << "Author: " << author << std::endl;
  sstrm << "Message: " << message << std::endl;
  if (head_hex.has_value()) {
    sstrm << "Previous: " << head_hex.value() << std::endl;
  }
  const std::string commit_text = sstrm.str();
  Data data(commit_text.begin(), commit_text.end());

  CompressedBinary compressed = git::compress_data(std::move(data));
  const SHA1_ID commit_hash = git::sha1_hash(std::span{compressed});
  if (!create_object_off_hex(git::to_hex(commit_hash), compressed, REF_PATH_)) {
    std::cout << "Not committed: Nothing changed in this commit" << std::endl;
    return;
  }

  std::ofstream ofile(GIT_PATH_ / "HEAD");
  ofile.write(reinterpret_cast<char *>(compressed.data()), compressed.size());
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
      create_object_off_hex(hex, data, OBJECT_PATH_);
      ids.push_back(std::move(hex));
    }
  }

  Data folder_binary;
  for (const auto &hex : ids) {
    for (const auto c : hex)
      folder_binary.push_back(c);
    folder_binary.push_back('\n');
  }

  const SHA1_ID folder_hash = git::sha1_hash(std::span{folder_binary});
  const auto hex = git::to_hex(folder_hash);
  if (create_object_off_hex(hex, folder_binary, OBJECT_PATH_)) {
    const std::string str(hex.begin(), hex.end());
    std::cout << "Folder hash: " << str << std::endl;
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
