#include "parser_impl.hpp"

#include "utils/diagnostic.hpp"

#include <string>

namespace gibc::parser
{
  using namespace ast;
  using lexer::Token;
  using lexer::TokenType;

  Program parse(const std::vector<lexer::Token> &tokens)
  {
    return Parser(tokens).program();
  }

  Parser::Parser(const std::vector<Token> &tokens) : stream(tokens)
  {
  }

  Program Parser::program()
  {
    Program result{};
    result.range.begin = stream.position();
    while (!stream.atEnd())
      result.items.push_back(item());
    result.range.end = stream.position();
    return result;
  }

  Name Parser::name()
  {
    const auto &token = stream.expect(T::Identifier);
    return {token.lexeme, token.range};
  }

  QualifiedPath Parser::path(Name owner)
  {
    const auto start = owner.range.begin;
    stream.expect(T::DoubleColon);
    auto member = name();
    return {std::move(owner), std::move(member), stream.rangeFrom(start)};
  }

  CommaList Parser::fields(T close)
  {
    // 空结构体写作 {}，空记录写作 |:|。
    if (close == T::Pipe)
    {
      if (stream.check(close))
        stream.expected("field or ':'");
      if (stream.match(T::Colon) && !stream.check(close))
        stream.expected(tokenTypeName(close));
    }
    return {stream, close};
  }

  TokenStream::TokenStream(const std::vector<Token> &tokens) : tokens(tokens)
  {
  }

  const Token &TokenStream::peek(std::size_t ahead) const
  {
    if (split && ahead == 0)
      return assignment;
    return tokens[index + ahead];
  }

  bool TokenStream::atEnd() const
  {
    return index == tokens.size();
  }

  bool TokenStream::check(TokenType type, std::size_t ahead) const
  {
    return ahead < tokens.size() - index && peek(ahead).type == type;
  }

  const Token &TokenStream::advance()
  {
    const Token &current = peek();
    split = false;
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
    const auto actual = atEnd() ? "end of input" : tokenTypeName(peek().type);
    fail("expected " + std::string(what) + ", got " + std::string(actual));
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
    assignment.range = peek().range;
    ++assignment.range.begin.offset;
    ++assignment.range.begin.column;
    split = true;
  }

  SourceLocation TokenStream::position() const
  {
    if (atEnd())
      return tokens.empty() ? SourceLocation{} : tokens.back().range.end;
    return peek().range.begin;
  }

  SourceRange TokenStream::rangeFrom(SourceLocation start) const
  {
    if (split)
      return {start, assignment.range.begin};
    return {start, index == 0 ? position() : tokens[index - 1].range.end};
  }

  CommaList::CommaList(TokenStream &stream, TokenType close) : stream(stream), close(close)
  {
  }

  bool CommaList::next()
  {
    if (first)
    {
      first = false;
      return !stream.match(close);
    }
    if (!stream.match(TokenType::Comma))
    {
      stream.expect(close);
      return false;
    }
    trailing = stream.match(close);
    return !trailing;
  }

  bool CommaList::trailingComma() const
  {
    return trailing;
  }

}
