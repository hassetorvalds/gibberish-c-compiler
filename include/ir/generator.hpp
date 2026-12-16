#pragma once

#include "ast/ast.hpp"
#include "ir/ir.hpp"

namespace gibc::ir
{
  // 预留生成入口。输入应已通过语义分析，变量引用均已绑定。
  Program generate(const ast::Program &program);
}
