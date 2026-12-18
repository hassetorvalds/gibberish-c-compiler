#include "scanner.hpp"

#include "utils/escape.hpp"

namespace gibc::lexer
{
  TokenType scanQuotedLiteral(Cursor &cursor)
  {
    const auto start = cursor.position();
    const char quote = cursor.peek();
    const bool character = quote == '\'';
    cursor.advance();
    std::size_t count = 0;
    while (cursor.peek() != quote)
    {
      if (cursor.atEnd())
        cursor.fail(start, character ? "unterminated character literal" : "unterminated string literal");
      if (cursor.peek() == '\\')
      {
        const auto escape = decodeEscape(cursor.remaining());
        if (escape.error)
          cursor.fail(escape.error);
        cursor.advanceAscii(escape.width);
      }
      else
      {
        cursor.advance();
      }
      ++count;
    }
    if (character && count != 1)
      cursor.fail(start, "character literal must contain one Unicode scalar");
    cursor.advance();
    return character ? TokenType::CHAR_LITERAL : TokenType::STRING_LITERAL;
  }
}
