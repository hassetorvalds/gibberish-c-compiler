#include "lexer/lexer.hpp"

namespace gibc
{
  bool Lexer::isDigit(char c)
  {
    return c >= '0' && c <= '9';
  }

  int Lexer::hexValue(char c)
  {
    if (isDigit(c))
      return c - '0';
    if (c >= 'a' && c <= 'f')
      return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
      return c - 'A' + 10;
    return -1;
  }

  void Lexer::scanDigits(Radix radix)
  {
    const bool hexadecimal = radix == Radix::Hexadecimal;
    const auto valid = [hexadecimal](char c)
    {
      return hexadecimal ? hexValue(c) >= 0 : isDigit(c);
    };

    if (peek() == '_')
      fail(cursor, "invalid digit separator");
    if (!valid(peek()))
      fail(cursor, hexadecimal ? "expected hexadecimal digit" : "expected decimal digit");

    while (valid(peek()))
    {
      advance();
      if (peek() == '_')
      {
        if (!valid(peek(1)))
          fail(cursor, "invalid digit separator");
        advance();
      }
    }
  }

  TokenType Lexer::scanTupleIndex()
  {
    while (isDigit(peek()))
      advance();
    if (isIdentifierStart(peek()))
      fail(cursor, "invalid tuple index");
    return TokenType::TUPLE_INDEX;
  }

  TokenType Lexer::scanNumber()
  {
    TokenType type = TokenType::INTEGER_LITERAL;
    if (peek() == '0' && peek(1) == 'x')
    {
      advance();
      advance();
      scanDigits(Radix::Hexadecimal);
    }
    else
    {
      scanDigits(Radix::Decimal);
      // 只在点号后有数字时进入小数部分，保留区间和成员访问。
      if (peek() == '.' && peek(1) == '_' && isDigit(peek(2)))
      {
        advance();
        fail(cursor, "invalid digit separator");
      }
      if (peek() == '.' && isDigit(peek(1)))
      {
        advance();
        scanDigits(Radix::Decimal);
        type = TokenType::FLOAT_LITERAL;
      }
      if (peek() == 'e' || peek() == 'E')
      {
        advance();
        if (peek() == '+' || peek() == '-')
          advance();
        scanDigits(Radix::Decimal);
        type = TokenType::FLOAT_LITERAL;
      }
    }

    if (isIdentifierStart(peek()))
      fail(cursor, "invalid numeric suffix");
    return type;
  }
}
