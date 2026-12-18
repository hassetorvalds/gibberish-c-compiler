#include "lexer/lexer.hpp"

#include "utils/escape.hpp"

#include <string_view>

namespace gibc::lexer
{
  void Lexer::scanEscape()
  {
    const auto escape = decodeEscape(std::string_view(source).substr(cursor.offset));
    if (escape.error)
      fail(escape.error);
    // 转义原文只含单行 ASCII 字符。
    cursor.offset += escape.width;
    cursor.column += escape.width;
  }

  TokenType Lexer::scanQuotedLiteral()
  {
    const SourceLocation start = cursor;
    const char quote = peek();
    const bool character = quote == '\'';
    advance();
    std::size_t count = 0;
    while (peek() != quote)
    {
      if (atEnd())
        fail(start, character ? "unterminated character literal" : "unterminated string literal");
      if (peek() == '\\')
        scanEscape();
      else
        advance();
      ++count;
    }
    if (character && count != 1)
      fail(start, "character literal must contain one Unicode scalar");
    advance();
    return character ? TokenType::CHAR_LITERAL : TokenType::STRING_LITERAL;
  }
} // namespace gibc::lexer
