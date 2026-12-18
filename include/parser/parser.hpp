#pragma once

#include "ast/ast.hpp"
#include "lexer/token.hpp"

#include <vector>

namespace gibc::parser
{
  // 空序列表示空程序，返回的 AST 独立于 Token 序列。
  ast::Program parse(const std::vector<lexer::Token> &tokens);
}
