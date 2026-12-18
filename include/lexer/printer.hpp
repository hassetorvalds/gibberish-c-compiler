#pragma once

#include "lexer/token.hpp"

#include <iosfwd>
#include <vector>

namespace gibc::lexer
{
  void print(const std::vector<Token> &tokens, std::ostream &out);
}
