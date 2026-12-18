#include "lexer/lexer.hpp"

#include "scanner.hpp"

#include <utility>

namespace gibc::lexer
{
  namespace
  {
    void skipTrivia(Cursor &cursor)
    {
      while (!cursor.atEnd())
      {
        const char c = cursor.peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
        {
          cursor.advance();
          continue;
        }
        if (c != '/' || cursor.peek(1) != '/')
          return;
        while (!cursor.atEnd() && cursor.peek() != '\r' && cursor.peek() != '\n')
          cursor.advance();
      }
    }

    TokenType scanIdentifier(Cursor &cursor)
    {
      const auto text = cursor.remaining();
      std::size_t length = 1;
      while (isIdentifierStart(cursor.peek(length)) || isDigit(cursor.peek(length)))
        ++length;
      cursor.advanceAscii(length);
      return fixedTokenType(text.substr(0, length)).value_or(TokenType::IDENTIFIER);
    }

    TokenType scanSymbol(Cursor &cursor)
    {
      // 最长的符号是 ..=。按最长匹配规则，>>= 拆成 > 和 >=。
      auto prefix = cursor.remaining().substr(0, 3);
      while (!prefix.empty())
      {
        if (const auto type = fixedTokenType(prefix))
        {
          cursor.advanceAscii(prefix.size());
          return *type;
        }
        prefix.remove_suffix(1);
      }

      if (cursor.peek() == '&')
        cursor.fail("unsupported operator &");
      if (cursor.peek() == '\0')
        cursor.fail("unexpected NUL character");
      const auto scalar = cursor.remaining().substr(0, cursor.utf8Width());
      cursor.fail("illegal character '" + std::string(scalar) + "'");
    }

    TokenType scanToken(Cursor &cursor, TokenType previous)
    {
      if (cursor.atEnd())
        return TokenType::END_OF_FILE;
      const char c = cursor.peek();
      if (isIdentifierStart(c))
        return scanIdentifier(cursor);
      if (isDigit(c))
        return previous == TokenType::DOT ? scanTupleIndex(cursor) : scanNumber(cursor);
      if (c == '\'' || c == '"')
        return scanQuotedLiteral(cursor);
      return scanSymbol(cursor);
    }
  }

  Lexer::Lexer(std::string text) : source(std::move(text))
  {
  }

  Token Lexer::nextToken()
  {
    Cursor cursor(source, position);
    skipTrivia(cursor);
    const auto start = position;
    const auto type = scanToken(cursor, previousType);
    previousType = type;
    return {type, source.substr(start.offset, position.offset - start.offset), {start, position}};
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
}
