#pragma once

#include "lexer/token.hpp"

#include <cstddef>
#include <string>
#include <string_view>

namespace gibc
{
  class Lexer
  {
  public:
    explicit Lexer(std::string text);
    Token nextToken();

  private:
    struct Cursor
    {
      std::size_t offset = 0;
      std::size_t line = 1;
      std::size_t column = 1;
    };

    enum class Radix
    {
      Decimal,
      Hexadecimal
    };

    std::string source;
    Cursor cursor;
    TokenType previousType = TokenType::END_OF_FILE;

    bool atEnd() const;
    char peek(std::size_t ahead = 0) const;
    void advance();
    std::size_t utf8Width() const;
    [[noreturn]] static void fail(Cursor position, std::string_view message);

    static bool isIdentifierStart(char c);
    static bool isDigit(char c);
    static int hexValue(char c);
    static bool isUnicodeScalar(char32_t value);

    void skipTrivia();
    TokenType scanToken();
    TokenType scanIdentifier();
    TokenType scanNumber();
    TokenType scanTupleIndex();
    void scanDigits(Radix radix);
    TokenType scanQuotedLiteral();
    void scanEscape();
    TokenType scanSymbol();
  };
} // namespace gibc
