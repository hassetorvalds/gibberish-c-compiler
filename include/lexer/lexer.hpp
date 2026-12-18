#pragma once

#include "lexer/cursor.hpp"
#include "lexer/token.hpp"

#include <optional>
#include <string>
#include <vector>

namespace gibc::lexer
{
  class Lexer
  {
  public:
    explicit Lexer(std::string text);

    // 跳过空白和注释后读取一个 Token，输入耗尽时返回空值。
    std::optional<Token> nextToken();

    // 从当前位置扫描到结束，只返回实际读到的 Token。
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
