#include "lexer/lexer.hpp"

#include <string_view>

namespace gibc
{
  void Lexer::scanEscape()
  {
    const SourceLocation start = cursor;
    advance(); // 反斜杠
    if (atEnd())
      fail(start, "incomplete escape");

    constexpr std::string_view simple = "ntr0\\'\"";
    if (simple.find(peek()) != std::string_view::npos)
    {
      advance();
      return;
    }

    if (peek() != 'u')
      fail(start, "unknown escape");
    advance();
    if (peek() != '{' || hexValue(peek(1)) < 0)
      fail(start, "invalid Unicode escape");
    advance();

    char32_t value = 0;
    while (peek() != '}')
    {
      const int digit = hexValue(peek());
      if (digit < 0)
        fail(start, "invalid Unicode escape");
      value = value * 16 + digit;
      if (value > 0x10FFFF)
        fail(start, "invalid Unicode scalar");
      advance();
    }
    if (!isUnicodeScalar(value))
      fail(start, "invalid Unicode scalar");
    advance();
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
} // namespace gibc
