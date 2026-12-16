#pragma once

#include "ast/ast.hpp"
#include "lexer/token.hpp"

#include <vector>

namespace gibc::parser
{
  // 预留递归下降入口。输入包含末尾 EOF，语法错误定位到当前 Token。
  ast::Program parse(const std::vector<Token> &tokens);
}
