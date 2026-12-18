#include "parser/parser.hpp"

namespace gibc::parser
{
  using namespace ast;

  Program parse(const std::vector<lexer::Token> &tokens)
  {
    return Parser(tokens).program();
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

  Program Parser::program()
  {
    Program result{};
    result.range.begin = stream.position();
    while (!stream.atEnd())
      result.items.push_back(item());
    result.range.end = stream.peek().range.end;
    return result;
  }

  bool Parser::CommaList::next()
  {
    if (first)
    {
      first = false;
      return !stream.match(close);
    }
    if (!stream.match(T::Comma))
    {
      stream.expect(close);
      return false;
    }
    trailing = stream.match(close);
    return !trailing;
  }

  Parser::CommaList Parser::fields(T close)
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
}
