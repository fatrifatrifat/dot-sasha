#include "git.h"
#include <cstring>

static const fs::path PROJECT_PATH = PROJECT_ROOT;
static constexpr std::string AUTHOR = "fatrifatrifat";

int main(int argc, char **argv) {
  static const fs::path path = PROJECT_PATH / ".rifat/HEAD";
  repo repository(PROJECT_PATH);
  if (argc == 1) {
    repository.print_head();
  } else if (strcmp(argv[1], "init") == 0) {
    repository.init(AUTHOR);
  } else if (strcmp(argv[1], "commit") == 0) {
    if (argc == 3) {
      std::cerr << "Error: missing commit message" << std::endl;
      return 1;
    } else if (argc >= 4) {
      if (strcmp(argv[2], "-m") == 0) {
        const std::string message = argv[3];
        repository.commit(message, AUTHOR);
        return 0;
      }
    }

    std::cerr << "Error: No arguments" << std::endl;
    return 69;
  } else {
    std::cerr << "Error: Ill-formed Arguments" << std::endl;
    return 67;
  }
}
