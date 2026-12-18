#pragma once

#include "lexer/token.hpp"

#include <deque>
#include <string_view>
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
    void expectTypeClose();
    SourceLocation previousEnd() const;

  protected:
    [[noreturn]] void expected(std::string_view what) const;
    [[noreturn]] void fail(std::string_view message) const;
    [[noreturn]] static void fail(SourceLocation position, std::string_view message);

  private:
    const std::vector<Token> &tokens;
    std::size_t index = 0;
    // 保留每次拆分 >= 生成的赋值号，后续拆分不影响已返回的引用。
    std::deque<Token> assignments;
    bool split = false;
  };
}
