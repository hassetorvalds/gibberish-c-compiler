#include "parser/parser.hpp"

#include "utils/diagnostic.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace gibc::parser
{
  using lexer::Token;
  using lexer::TokenType;

  Parser::TokenStream::TokenStream(const std::vector<Token> &tokens) : tokens(tokens)
  {
    if (tokens.empty() || tokens.back().type != TokenType::EndOfFile ||
        std::any_of(tokens.begin(), tokens.end() - 1,
                    [](const Token &token)
                    {
                      return token.type == TokenType::EndOfFile;
                    }))
      throw std::invalid_argument("TokenStream requires exactly one EOF at the end");
  }

  const Token &Parser::TokenStream::peek(std::size_t ahead) const
  {
    if (split && ahead == 0)
      return assignment;
    if (ahead >= tokens.size() - index)
      return tokens.back();
    return tokens[index + ahead];
  }

  bool Parser::TokenStream::atEnd() const
  {
    return check(TokenType::EndOfFile);
  }

  bool Parser::TokenStream::check(TokenType type) const
  {
    return peek().type == type;
  }

  const Token &Parser::TokenStream::advance()
  {
    const Token &current = peek();
    split = false;
    if (current.type != TokenType::EndOfFile)
      ++index;
    return current;
  }

  bool Parser::TokenStream::match(TokenType type)
  {
    if (!check(type))
      return false;
    advance();
    return true;
  }

  const Token &Parser::TokenStream::expect(TokenType type)
  {
    if (!check(type))
      expected(tokenTypeName(type));
    return advance();
  }

  void Parser::TokenStream::expected(std::string_view what) const
  {
    fail("expected " + std::string(what) + ", got " + std::string(tokenTypeName(peek().type)));
  }

  void Parser::TokenStream::fail(std::string_view message) const
  {
    fail(position(), message);
  }

  void Parser::TokenStream::fail(SourceLocation position, std::string_view message)
  {
    throw Diagnostic(Stage::Parser, position, message);
  }

  void Parser::TokenStream::expectTypeClose()
  {
    if (!check(TokenType::GreaterEqual))
    {
      expect(TokenType::Greater);
      return;
    }
    assignment.range = peek().range;
    ++assignment.range.begin.offset;
    ++assignment.range.begin.column;
    split = true;
  }

  SourceLocation Parser::TokenStream::position() const
  {
    return peek().range.begin;
  }

  SourceRange Parser::TokenStream::rangeFrom(SourceLocation start) const
  {
    if (split)
      return {start, assignment.range.begin};
    return {start, index == 0 ? position() : tokens[index - 1].range.end};
  }
}
