#include "lexer/lexer.hpp"

namespace gibc::lexer
{
  bool Lexer::isIdentifierStart(char c)
  {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
  }

  TokenType Lexer::scanIdentifier()
  {
    const auto start = cursor.offset;
    while (isIdentifierStart(peek()) || isDigit(peek()))
      advance();

    const auto word = std::string_view(source).substr(start, cursor.offset - start);
    return fixedTokenType(word).value_or(TokenType::IDENTIFIER);
  }
}
