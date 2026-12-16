#pragma once

#include "lexer/token.hpp"

#include <vector>

namespace gibc::parser
{
  // 借用 parse() 的输入。使用期间原序列须保持有效且不可修改。
  class TokenStream
  {
  public:
    explicit TokenStream(const std::vector<Token> &tokens);
    TokenStream(const std::vector<Token> &&) = delete;

    const Token &peek(std::size_t ahead = 0) const;
    bool atEnd() const;
    bool check(TokenType type) const;
    const Token &advance();
    bool match(TokenType type);
    const Token &expect(TokenType type);

  private:
    const std::vector<Token> &tokens;
    std::size_t index = 0;
  };
}
