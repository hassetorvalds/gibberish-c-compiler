#include "lexer/lexer.hpp"

#include <utility>

namespace gibc::lexer
{
  Lexer::Lexer(std::string text) : cursor(std::move(text))
  {
  }

  Token Lexer::nextToken()
  {
    skipTrivia();
    const auto start = cursor.position();
    const auto type = scanToken();
    afterDot = type == TokenType::DOT;
    return {type, std::string(cursor.since(start)), {start, cursor.position()}};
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

  void Lexer::skipTrivia()
  {
    while (!cursor.atEnd())
    {
      const char c = cursor.peek();
      if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
        cursor.advance();
      else if (c == '/' && cursor.peek(1) == '/')
      {
        while (!cursor.atEnd() && cursor.peek() != '\r' && cursor.peek() != '\n')
          cursor.advance();
      }
      else
        return;
    }
  }

  TokenType Lexer::scanToken()
  {
    if (cursor.atEnd())
      return TokenType::END_OF_FILE;

    const char c = cursor.peek();
    if (isIdentifierStart(c))
      return scanIdentifier();
    if (isDigit(c))
      return afterDot ? scanTupleIndex() : scanNumber();
    if (c == '\'' || c == '"')
      return scanQuotedLiteral();
    return scanSymbol();
  }

  bool Lexer::isDigit(char c)
  {
    return c >= '0' && c <= '9';
  }

  bool Lexer::isIdentifierStart(char c)
  {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
  }

  TokenType Lexer::scanIdentifier()
  {
    const auto start = cursor.position();
    while (isIdentifierStart(cursor.peek()) || isDigit(cursor.peek()))
      cursor.advance();
    return fixedTokenType(cursor.since(start)).value_or(TokenType::IDENTIFIER);
  }

  TokenType Lexer::scanSymbol()
  {
    auto prefix = cursor.remaining().substr(0, 3);
    while (!prefix.empty())
    {
      if (const auto type = fixedTokenType(prefix))
      {
        cursor.advance(prefix.size());
        return *type;
      }
      prefix.remove_suffix(1);
    }

    if (cursor.peek() == '&')
      cursor.fail("unsupported operator &");
    if (cursor.peek() == '\0')
      cursor.fail("unexpected NUL character");
    cursor.fail("illegal character '" + std::string(cursor.current()) + "'");
  }
}
