#include "lexer/lexer.hpp"

namespace gibc::lexer
{
  TokenType Lexer::scanTupleIndex()
  {
    while (isDigit(cursor.peek()))
      cursor.advance();
    if (isIdentifierStart(cursor.peek()))
      cursor.fail("invalid tuple index");
    return TokenType::TUPLE_INDEX;
  }

  TokenType Lexer::scanNumber()
  {
    TokenType type = TokenType::INTEGER_LITERAL;
    if (cursor.peek() == '0' && cursor.peek(1) == 'x')
    {
      cursor.advance(2);
      scanDigits(Radix::Hexadecimal);
    }
    else
    {
      type = scanDecimal();
    }

    if (isIdentifierStart(cursor.peek()))
      cursor.fail("invalid numeric suffix");
    return type;
  }

  TokenType Lexer::scanDecimal()
  {
    scanDigits(Radix::Decimal);
    // 1._5 是非法小数，1._x 是成员访问，1..5 是区间。
    if (cursor.peek() == '.' && cursor.peek(1) == '_' && isDigit(cursor.peek(2)))
    {
      cursor.advance();
      cursor.fail("invalid digit separator");
    }

    const bool fraction = cursor.peek() == '.' && isDigit(cursor.peek(1));
    if (fraction)
    {
      cursor.advance();
      scanDigits(Radix::Decimal);
    }

    const bool exponent = cursor.peek() == 'e' || cursor.peek() == 'E';
    if (exponent)
    {
      cursor.advance();
      if (cursor.peek() == '+' || cursor.peek() == '-')
        cursor.advance();
      scanDigits(Radix::Decimal);
    }
    return fraction || exponent ? TokenType::FLOAT_LITERAL : TokenType::INTEGER_LITERAL;
  }

  void Lexer::scanDigits(Radix radix)
  {
    const auto valid = [radix](char c)
    {
      return isDigit(c) || (radix == Radix::Hexadecimal && ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')));
    };

    if (cursor.peek() == '_')
      cursor.fail("invalid digit separator");
    if (!valid(cursor.peek()))
      cursor.fail(radix == Radix::Hexadecimal ? "expected hexadecimal digit" : "expected decimal digit");

    while (valid(cursor.peek()))
    {
      cursor.advance();
      if (cursor.peek() == '_')
      {
        if (!valid(cursor.peek(1)))
          cursor.fail("invalid digit separator");
        cursor.advance();
      }
    }
  }
}
