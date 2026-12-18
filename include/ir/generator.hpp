#pragma once

#include "ast/ast.hpp"

#include <iosfwd>

namespace gibc::ir
{
  // 预留 LLVM IR 文本生成入口。输入须已完成名称绑定和类型检查。
  void generate(const ast::Program &program, std::ostream &out);
}
