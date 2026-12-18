#include "parser/parser.hpp"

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
    while (const auto op = binaryOp(stream.peek().type))
    {
      if (op->precedence <= parent)
        break;
      stream.advance();
      // 右侧只吸收更高优先级的运算，同级运算留给本层从左向右处理。
      auto right = binary(context, op->precedence).node;
      left = {std::make_unique<BinaryExpr>(std::move(left.node), op->op, std::move(right), stream.rangeFrom(start))};
      if (op->precedence == Precedence::Comparison)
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
}
