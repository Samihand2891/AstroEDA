
// Pipeline: source text -> tokenize() -> run() handles directives -> expand() macros

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using Tokens = std::vector<std::string>;

