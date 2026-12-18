#include "parser/token_stream.hpp"

#include "utils/diagnostic.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace gibc::parser
{
  using lexer::Token;
  using lexer::TokenType;

  TokenStream::TokenStream(const std::vector<Token> &tokens) : tokens(tokens)
  {
    if (tokens.empty() || tokens.back().type != TokenType::EndOfFile ||
        std::any_of(tokens.begin(), tokens.end() - 1,
                    [](const Token &token)
                    {
                      return token.type == TokenType::EndOfFile;
                    }))
      throw std::invalid_argument("TokenStream requires exactly one EOF at the end");
  }

  const Token &TokenStream::peek(std::size_t ahead) const
  {
    if (split && ahead == 0)
      return assignments.back();
    if (ahead >= tokens.size() - index)
      return tokens.back();
    return tokens[index + ahead];
  }

  bool TokenStream::atEnd() const
  {
    return check(TokenType::EndOfFile);
  }

  bool TokenStream::check(TokenType type) const
  {
    return peek().type == type;
  }

  const Token &TokenStream::advance()
  {
    const Token &current = peek();
    split = false;
    if (current.type != TokenType::EndOfFile)
      ++index;
    return current;
  }

  bool TokenStream::match(TokenType type)
  {
    if (!check(type))
      return false;
    advance();
    return true;
  }

  const Token &TokenStream::expect(TokenType type)
  {
    if (!check(type))
      expected(tokenTypeName(type));
    return advance();
  }

  void TokenStream::expected(std::string_view what) const
  {
    fail("expected " + std::string(what) + ", got " + std::string(tokenTypeName(peek().type)));
  }

  void TokenStream::fail(std::string_view message) const
  {
    fail(position(), message);
  }

  void TokenStream::fail(SourceLocation position, std::string_view message)
  {
    throw Diagnostic(Stage::Parser, position, message);
  }

  void TokenStream::expectTypeClose()
  {
    if (!check(TokenType::GreaterEqual))
    {
      expect(TokenType::Greater);
      return;
    }
    auto range = peek().range;
    ++range.begin.offset;
    ++range.begin.column;
    assignments.push_back({TokenType::Assign, "=", range});
    split = true;
  }

  SourceLocation TokenStream::position() const
  {
    return peek().range.begin;
  }

  SourceRange TokenStream::rangeFrom(SourceLocation start) const
  {
    return {start, previousEnd()};
  }

  SourceLocation TokenStream::previousEnd() const
  {
    if (split)
      return assignments.back().range.begin;
    return index == 0 ? position() : tokens[index - 1].range.end;
  }
}
