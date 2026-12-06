#ifndef TOOLS_HPP
#define TOOLS_HPP

#include <string>
#include <fstream>
#include <sstream>

class FileReader {
  std::string content;

public:
  explicit FileReader(const std::string &path);
  const std::string &getContent() const;
};

#endif
