#pragma once

#include "lexer/cursor.hpp"
#include "lexer/token.hpp"

#include <string>
#include <vector>

namespace gibc::lexer
{
  class Lexer
  {
  public:
    explicit Lexer(std::string text);

    // 到达末尾后重复返回同一位置的 EOF。
    Token nextToken();

    // 从当前位置扫描，结果包含唯一的末尾 EOF。
    std::vector<Token> tokenize();

  private:
    enum class Radix
    {
      Decimal,
      Hexadecimal
    };

    Cursor cursor;
    bool afterDot = false;

    void skipTrivia();
    TokenType scanToken();
    TokenType scanIdentifier();
    TokenType scanSymbol();
    TokenType scanQuotedLiteral();
    TokenType scanTupleIndex();
    TokenType scanNumber();

    TokenType scanDecimal();
    void scanDigits(Radix radix);

    static bool isDigit(char c);
    static bool isIdentifierStart(char c);
  };
}
