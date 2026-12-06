#include "tools.hpp"

FileReader::FileReader(const std::string &path) {
  // std::cout << path << std::endl;
  std::ifstream file(path);
  std::stringstream ss;
  ss << file.rdbuf();
  content = ss.str();
}
const std::string &FileReader::getContent() const { return content; }
