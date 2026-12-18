#include "lexer/lexer.hpp"

#include "utils/diagnostic.hpp"

#include <utility>

namespace gibc
{
  Lexer::Lexer(std::string text) : source(std::move(text))
  {
  }

  bool Lexer::atEnd() const
  {
    return cursor.offset >= source.size();
  }

  char Lexer::peek(std::size_t ahead) const
  {
    if (ahead >= source.size() - cursor.offset)
      return '\0';
    return source[cursor.offset + ahead];
  }

  bool Lexer::isUnicodeScalar(char32_t value)
  {
    return value <= 0x10FFFF && !(value >= 0xD800 && value <= 0xDFFF);
  }

  std::size_t Lexer::utf8Width() const
  {
    const auto first = static_cast<unsigned char>(peek());
    if (first < 0x80)
      return 1;
    if (first < 0xC2 || first > 0xF4)
      fail("invalid UTF-8");

    const std::size_t width = first < 0xE0 ? 2 : first < 0xF0 ? 3 : 4;
    char32_t value = first & (0x7F >> width);
    for (std::size_t i = 1; i < width; ++i)
    {
      const auto byte = static_cast<unsigned char>(peek(i));
      if ((byte & 0xC0) != 0x80)
        fail("invalid UTF-8");
      value = (value << 6) | (byte & 0x3F);
    }
    // 拒绝过长编码、代理码点和超出 Unicode 范围的值。
    if ((width == 3 && value < 0x800) || (width == 4 && value < 0x10000) || !isUnicodeScalar(value))
      fail("invalid UTF-8");
    return width;
  }

  void Lexer::advance()
  {
    if (atEnd())
      return;

    const char c = peek();
    cursor.offset += utf8Width();
    if (c == '\r' || c == '\n')
    {
      // 每次消费一个标量值，CRLF 只换行一次。
      if (c != '\n' || cursor.offset < 2 || source[cursor.offset - 2] != '\r')
        ++cursor.line;
      cursor.column = 1;
    }
    else
    {
      ++cursor.column;
    }
  }

  void Lexer::fail(std::string_view message) const
  {
    fail(cursor, message);
  }

  void Lexer::fail(SourceLocation position, std::string_view message)
  {
    throw Diagnostic(Stage::Lexer, position, message);
  }

  std::vector<Token> Lexer::tokenize()
  {
    std::vector<Token> tokens;
    do
    {
      tokens.push_back(nextToken());
    } while (tokens.back().type != TokenType::END_OF_FILE);
    return tokens;
  }

  Token Lexer::nextToken()
  {
    skipTrivia();
    const SourceLocation start = cursor;
    const TokenType type = scanToken();
    previousType = type;
    return {type, source.substr(start.offset, cursor.offset - start.offset), {start, cursor}};
  }

  TokenType Lexer::scanToken()
  {
    if (atEnd())
      return TokenType::END_OF_FILE;
    if (isIdentifierStart(peek()))
      return scanIdentifier();
    if (isDigit(peek()))
      return previousType == TokenType::DOT ? scanTupleIndex() : scanNumber();
    if (peek() == '\'' || peek() == '"')
      return scanQuotedLiteral();
    return scanSymbol();
  }
}
