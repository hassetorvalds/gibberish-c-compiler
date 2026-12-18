#pragma once

#include "lexer/token.hpp"

#include <string>
#include <vector>

namespace gibc::lexer
{
  class Lexer
  {
  public:
    explicit Lexer(std::string text);
    // 到达末尾后重复返回同一位置的 EOF。
    Token nextToken();
    // 从当前位置扫描，结果包含唯一的末尾 EOF。
    std::vector<Token> tokenize();

  private:
    std::string source;
    SourceLocation position;
    TokenType previousType = TokenType::END_OF_FILE;
  };
}
