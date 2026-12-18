#pragma once

#include "cursor.hpp"
#include "lexer/token.hpp"

namespace gibc::lexer
{
  constexpr bool isIdentifierStart(char c)
  {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
  }

  constexpr bool isDigit(char c)
  {
    return c >= '0' && c <= '9';
  }

  TokenType scanNumber(Cursor &cursor);
  TokenType scanTupleIndex(Cursor &cursor);
  TokenType scanQuotedLiteral(Cursor &cursor);
}
