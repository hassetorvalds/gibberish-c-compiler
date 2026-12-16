#pragma once

#include "ast/ast.hpp"

#include <iosfwd>

namespace gibc::ast
{
  // 预留给 --ast，在语义分析前输出语法树。
  void print(const Program &program, std::ostream &out);
}
