#pragma once

#include "ast/ast.hpp"

#include <iosfwd>

namespace gibc::ast
{
  // 按源码顺序输出语法树，每层缩进两个空格。
  void print(const Program &program, std::ostream &out);
}
