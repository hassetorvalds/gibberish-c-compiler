#pragma once

#include "ast/ast.hpp"

#include <iosfwd>

namespace gibc::ast
{
  void print(const Program &program, std::ostream &out);
}
