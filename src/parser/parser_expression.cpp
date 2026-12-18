#include "parser_impl.hpp"

namespace gibc::parser
{
  using namespace ast;

  std::optional<Parser::BinaryOperator> Parser::binaryOp(T token)
  {
    switch (token)
    {
    case T::OrOr:
      return BinaryOperator{BinaryOp::Or, Precedence::LogicalOr};
    case T::AndAnd:
      return BinaryOperator{BinaryOp::And, Precedence::LogicalAnd};
    case T::Less:
      return BinaryOperator{BinaryOp::Lt, Precedence::Comparison};
    case T::LessEqual:
      return BinaryOperator{BinaryOp::Le, Precedence::Comparison};
    case T::Greater:
      return BinaryOperator{BinaryOp::Gt, Precedence::Comparison};
    case T::GreaterEqual:
      return BinaryOperator{BinaryOp::Ge, Precedence::Comparison};
    case T::EqualEqual:
      return BinaryOperator{BinaryOp::Eq, Precedence::Comparison};
    case T::BangEqual:
      return BinaryOperator{BinaryOp::Ne, Precedence::Comparison};
    case T::Plus:
      return BinaryOperator{BinaryOp::Add, Precedence::Additive};
    case T::Minus:
      return BinaryOperator{BinaryOp::Sub, Precedence::Additive};
    case T::Star:
      return BinaryOperator{BinaryOp::Mul, Precedence::Multiplicative};
    case T::Slash:
      return BinaryOperator{BinaryOp::Div, Precedence::Multiplicative};
    case T::Percent:
      return BinaryOperator{BinaryOp::Mod, Precedence::Multiplicative};
    default:
      return std::nullopt;
    }
  }

  ExprPtr Parser::expression(ExprContext context)
  {
    return rangeSuffix(binary(context), context).node;
  }

  Parser::ParsedExpr Parser::rangeSuffix(ParsedExpr start, ExprContext context)
  {
    if (!stream.check(T::Range) && !stream.check(T::RangeInclusive))
      return start;
    const auto begin = start.node->range.begin;
    const bool inclusive = stream.advance().type == T::RangeInclusive;
    auto range = std::make_unique<RangeExpr>(std::move(start.node), binary(context).node, inclusive);
    if (stream.match(T::Colon))
      range->step = binary(context).node;
    if (stream.check(T::Range) || stream.check(T::RangeInclusive))
      stream.fail("range operators cannot be chained");
    range->range = stream.rangeFrom(begin);
    return {std::move(range)};
  }

  Parser::ParsedExpr Parser::binary(ExprContext context, Precedence parent)
  {
    const auto start = stream.position();
    auto left = unary(context);
    while (!stream.atEnd())
    {
      const auto op = binaryOp(stream.peek().type);
      if (!op || op->precedence <= parent)
        break;
      stream.advance();
      // 右侧只吸收更高优先级的运算，同级运算留给本层从左向右处理。
      auto right = binary(context, op->precedence).node;
      left = {std::make_unique<BinaryExpr>(std::move(left.node), op->op, std::move(right), stream.rangeFrom(start))};
      if (op->precedence == Precedence::Comparison && !stream.atEnd())
      {
        const auto next = binaryOp(stream.peek().type);
        if (next && next->precedence == Precedence::Comparison)
          stream.fail("comparison operators cannot be chained");
      }
    }
    return left;
  }

  Parser::ParsedExpr Parser::unary(ExprContext context)
  {
    const auto start = stream.position();
    if (stream.check(T::Minus) || stream.check(T::Bang))
    {
      const auto op = stream.advance().type == T::Minus ? UnaryOp::Neg : UnaryOp::Not;
      auto operand = unary(context).node;
      return {std::make_unique<UnaryExpr>(op, std::move(operand), stream.rangeFrom(start))};
    }
    auto expr = postfix(context);
    while (stream.match(T::KwAs))
    {
      auto target = type();
      expr = {std::make_unique<CastExpr>(std::move(expr.node), std::move(target), stream.rangeFrom(start))};
    }
    return expr;
  }

  Parser::ParsedExpr Parser::postfix(ExprContext context)
  {
    const auto start = stream.position();
    auto expr = primary(context);
    while (true)
    {
      if (stream.match(T::LeftParen))
      {
        auto call = std::make_unique<CallExpr>(std::move(expr.node));
        CommaList arguments(stream, T::RightParen);
        while (arguments.next())
          call->arguments.push_back(expression());
        call->trailingComma = arguments.trailingComma();
        expr = {std::move(call)};
      }
      else if (stream.match(T::Dot))
      {
        if (stream.check(T::TupleIndex))
          expr = {std::make_unique<TupleIndexExpr>(std::move(expr.node), tupleIndex())};
        else
          expr = {std::make_unique<MemberExpr>(std::move(expr.node), name())};
      }
      else if (stream.match(T::LeftBracket))
      {
        expr = {std::make_unique<IndexExpr>(std::move(expr.node), expression())};
        stream.expect(T::RightBracket);
      }
      else
        return expr;
      expr.node->range = stream.rangeFrom(start);
    }
  }

  Parser::ParsedExpr Parser::primary(ExprContext context)
  {
    if (stream.atEnd())
      stream.expected("expression");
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
