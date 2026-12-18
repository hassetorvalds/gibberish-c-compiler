#include "parser/parser.hpp"

namespace gibc::parser
{
  using namespace ast;

  Parser::ParsedExpr Parser::primary(ExprContext context)
  {
    switch (stream.peek().type)
    {
    case T::LeftBrace:
      return braceExpression();
    case T::KwIf:
      return {ifExpression(), Semicolon::Optional};
    case T::KwMatch:
      return {matchExpression(), Semicolon::Optional};
    case T::KwSelf:
      return {std::make_unique<SelfExpr>(stream.advance().range)};
    case T::Identifier:
      return {namedExpression(context)};
    case T::LeftParen:
      return {parentheses()};
    case T::LeftBracket:
      return {listExpression()};
    case T::Pipe:
      return {std::make_unique<RecordExpr>(record())};
    default:
      if (auto value = literal())
        return {std::move(value)};
      stream.expected("expression");
    }
  }

  ExprPtr Parser::listExpression()
  {
    const auto start = stream.expect(T::LeftBracket).range.begin;
    auto list = std::make_unique<ListExpr>();
    CommaList elements(stream, T::RightBracket);
    while (elements.next())
      list->elements.push_back(expression());
    list->range = stream.rangeFrom(start);
    return list;
  }

  ExprPtr Parser::namedExpression(ExprContext context)
  {
    const auto start = stream.position();
    auto id = name();
    if (stream.check(T::DoubleColon))
    {
      auto qualified = path(std::move(id));
      if (!stream.check(T::Pipe))
        return std::make_unique<PathExpr>(std::move(qualified));
      auto payload = record();
      return std::make_unique<RecordVariantExpr>(std::move(qualified), std::move(payload), stream.rangeFrom(start));
    }
    if (context == ExprContext::Normal && stream.match(T::LeftBrace))
    {
      auto result = std::make_unique<StructExpr>(std::move(id));
      result->fields = initializers(T::RightBrace);
      result->range = stream.rangeFrom(start);
      return result;
    }
    return std::make_unique<VariableExpr>(std::move(id.text), id.range);
  }

  ExprPtr Parser::parentheses()
  {
    const auto start = stream.expect(T::LeftParen).range.begin;
    if (stream.match(T::RightParen))
      return std::make_unique<UnitLiteral>(stream.rangeFrom(start));
    auto first = expression();
    if (!stream.match(T::Comma))
    {
      stream.expect(T::RightParen);
      first->range = stream.rangeFrom(start);
      return first;
    }
    auto tuple = std::make_unique<TupleExpr>();
    tuple->elements.push_back(std::move(first));
    CommaList elements(stream, T::RightParen);
    while (elements.next())
      tuple->elements.push_back(expression());
    tuple->range = stream.rangeFrom(start);
    return tuple;
  }

  std::vector<FieldInit> Parser::initializers(T close)
  {
    std::vector<FieldInit> result;
    auto list = fields(close);
    while (list.next())
    {
      const auto start = stream.position();
      auto field = name();
      auto value = stream.match(T::Colon) ? expression() : std::make_unique<VariableExpr>(field.text, field.range);
      result.push_back({std::move(field), std::move(value), stream.rangeFrom(start)});
    }
    return result;
  }

  RecordExpr Parser::record()
  {
    const auto start = stream.expect(T::Pipe).range.begin;
    RecordExpr result;
    result.fields = initializers(T::Pipe);
    result.range = stream.rangeFrom(start);
    return result;
  }

  ExprPtr Parser::ifExpression()
  {
    const auto start = stream.position();
    auto result = std::make_unique<IfExpr>();
    do
    {
      const auto begin = stream.advance().range.begin;
      result->branches.push_back({expression(ExprContext::Header), block(), stream.rangeFrom(begin)});
    } while (stream.check(T::KwElif));
    if (stream.match(T::KwElse))
      result->otherwise = block();
    result->range = stream.rangeFrom(start);
    return result;
  }

  ExprPtr Parser::matchExpression()
  {
    const auto start = stream.expect(T::KwMatch).range.begin;
    auto result = std::make_unique<MatchExpr>(expression(ExprContext::Header));
    stream.expect(T::LeftBrace);
    CommaList arms(stream, T::RightBrace);
    while (arms.next())
    {
      const auto begin = stream.position();
      auto binding = pattern();
      ExprPtr guard;
      if (stream.match(T::KwIf))
        guard = expression();
      stream.expect(T::FatArrow);
      result->arms.push_back({std::move(binding), std::move(guard), expression(), stream.rangeFrom(begin)});
    }
    result->range = stream.rangeFrom(start);
    return result;
  }
}
