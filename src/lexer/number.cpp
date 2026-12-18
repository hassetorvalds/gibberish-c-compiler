#include "scanner.hpp"

namespace gibc::lexer
{
  namespace
  {
    enum class Radix
    {
      Decimal,
      Hexadecimal
    };

    void scanDigits(Cursor &cursor, Radix radix)
    {
      const bool hexadecimal = radix == Radix::Hexadecimal;
      const auto valid = [hexadecimal](char c)
      {
        return isDigit(c) || (hexadecimal && ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')));
      };

      if (cursor.peek() == '_')
        cursor.fail("invalid digit separator");
      if (!valid(cursor.peek()))
        cursor.fail(hexadecimal ? "expected hexadecimal digit" : "expected decimal digit");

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

  TokenType scanTupleIndex(Cursor &cursor)
  {
    while (isDigit(cursor.peek()))
      cursor.advance();
    if (isIdentifierStart(cursor.peek()))
      cursor.fail("invalid tuple index");
    return TokenType::TUPLE_INDEX;
  }

  TokenType scanNumber(Cursor &cursor)
  {
    TokenType type = TokenType::INTEGER_LITERAL;
    if (cursor.peek() == '0' && cursor.peek(1) == 'x')
    {
      cursor.advanceAscii(2);
      scanDigits(cursor, Radix::Hexadecimal);
    }
    else
    {
      scanDigits(cursor, Radix::Decimal);
      // 只在点号后有数字时进入小数部分，保留区间和成员访问。
      if (cursor.peek() == '.' && cursor.peek(1) == '_' && isDigit(cursor.peek(2)))
      {
        cursor.advance();
        cursor.fail("invalid digit separator");
      }
      if (cursor.peek() == '.' && isDigit(cursor.peek(1)))
      {
        cursor.advance();
        scanDigits(cursor, Radix::Decimal);
        type = TokenType::FLOAT_LITERAL;
      }
      if (cursor.peek() == 'e' || cursor.peek() == 'E')
      {
        cursor.advance();
        if (cursor.peek() == '+' || cursor.peek() == '-')
          cursor.advance();
        scanDigits(cursor, Radix::Decimal);
        type = TokenType::FLOAT_LITERAL;
      }
    }

    if (isIdentifierStart(cursor.peek()))
      cursor.fail("invalid numeric suffix");
    return type;
  }
}
