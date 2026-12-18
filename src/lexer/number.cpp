#include "lexer/lexer.hpp"

namespace gibc::lexer
{
  bool Lexer::isDigit(char c)
  {
    return c >= '0' && c <= '9';
  }

  void Lexer::scanDigits(Radix radix)
  {
    const bool hexadecimal = radix == Radix::Hexadecimal;
    const auto valid = [hexadecimal](char c)
    {
      return isDigit(c) || (hexadecimal && ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')));
    };

    if (peek() == '_')
      fail("invalid digit separator");
    if (!valid(peek()))
      fail(hexadecimal ? "expected hexadecimal digit" : "expected decimal digit");

    while (valid(peek()))
    {
      advance();
      if (peek() == '_')
      {
        if (!valid(peek(1)))
          fail("invalid digit separator");
        advance();
      }
    }
  }

  TokenType Lexer::scanTupleIndex()
  {
    while (isDigit(peek()))
      advance();
    if (isIdentifierStart(peek()))
      fail("invalid tuple index");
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
        fail("invalid digit separator");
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
      fail("invalid numeric suffix");
    return type;
  }
}
