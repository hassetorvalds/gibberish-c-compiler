#pragma once

#include "ast/ast.hpp"

namespace gibc::semantic
{
  // 预留给 --check。成功时将所有名称绑定到符号编号，供 IR 生成使用。
  void analyze(ast::Program &program);
}
