#include "lexer/lexer.hpp"

#include "utils/diagnostic.hpp"
#include "utils/utf8.hpp"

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

  std::size_t Lexer::utf8Width() const
  {
    if (static_cast<unsigned char>(peek()) < 0x80)
      return 1;
    const auto scalar = decodeUtf8(std::string_view(source).substr(cursor.offset));
    if (scalar.error)
      fail(scalar.error);
    return scalar.width;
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
