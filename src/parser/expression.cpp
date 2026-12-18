#include "parser_impl.hpp"

namespace gibc::parser
{
  using namespace ast;

  namespace
  {
    constexpr int comparison = 3;

    struct Operator
    {
      BinaryOp op;
      int precedence;
    };

    std::optional<Operator> binaryOp(T token)
    {
      switch (token)
      {
      case T::OrOr:
        return Operator{BinaryOp::Or, 1};
      case T::AndAnd:
        return Operator{BinaryOp::And, 2};
      case T::Less:
        return Operator{BinaryOp::Lt, comparison};
      case T::LessEqual:
        return Operator{BinaryOp::Le, comparison};
      case T::Greater:
        return Operator{BinaryOp::Gt, comparison};
      case T::GreaterEqual:
        return Operator{BinaryOp::Ge, comparison};
      case T::EqualEqual:
        return Operator{BinaryOp::Eq, comparison};
      case T::BangEqual:
        return Operator{BinaryOp::Ne, comparison};
      case T::Plus:
        return Operator{BinaryOp::Add, 4};
      case T::Minus:
        return Operator{BinaryOp::Sub, 4};
      case T::Star:
        return Operator{BinaryOp::Mul, 5};
      case T::Slash:
        return Operator{BinaryOp::Div, 5};
      case T::Percent:
        return Operator{BinaryOp::Mod, 5};
      default:
        return std::nullopt;
      }
    }
  }

  ExprPtr Parser::expression(Context context)
  {
    return rangeSuffix(binary(context), context);
  }

  ExprPtr Parser::rangeSuffix(ExprPtr start, Context context)
  {
    if (!stream.check(T::Range) && !stream.check(T::RangeInclusive))
      return start;
    const auto begin = start->range.begin;
    const bool inclusive = stream.advance().type == T::RangeInclusive;
    auto range = std::make_unique<RangeExpr>(std::move(start), binary(context), inclusive);
    if (stream.match(T::Colon))
      range->step = binary(context);
    if (stream.check(T::Range) || stream.check(T::RangeInclusive))
      stream.fail("range operators cannot be chained");
    range->range = stream.rangeFrom(begin);
    return range;
  }

  ExprPtr Parser::binary(Context context, int minimum)
  {
    const auto start = stream.position();
    auto left = unary(context);
    while (const auto op = binaryOp(stream.peek().type))
    {
      if (op->precedence < minimum)
        break;
      stream.advance();
      // 右侧只吸收更高优先级的运算，同级运算留给本层从左向右处理。
      auto right = binary(context, op->precedence + 1);
      left = std::make_unique<BinaryExpr>(std::move(left), op->op, std::move(right), stream.rangeFrom(start));
      if (op->precedence == comparison)
      {
        const auto next = binaryOp(stream.peek().type);
        if (next && next->precedence == comparison)
          stream.fail("comparison operators cannot be chained");
      }
    }
    return left;
  }

  ExprPtr Parser::unary(Context context)
  {
    const auto start = stream.position();
    if (stream.check(T::Minus) || stream.check(T::Bang))
    {
      const auto op = stream.advance().type == T::Minus ? UnaryOp::Neg : UnaryOp::Not;
      auto operand = unary(context);
      return std::make_unique<UnaryExpr>(op, std::move(operand), stream.rangeFrom(start));
    }
    auto expr = postfix(context);
    while (stream.match(T::KwAs))
    {
      auto target = type();
      expr = std::make_unique<CastExpr>(std::move(expr), std::move(target), stream.rangeFrom(start));
    }
    return expr;
  }

  ExprPtr Parser::postfix(Context context)
  {
    const auto start = stream.position();
    auto expr = primary(context);
    while (true)
    {
      if (stream.match(T::LeftParen))
      {
        auto call = std::make_unique<CallExpr>(std::move(expr));
        call->trailingComma = commaList(T::RightParen,
                                        [&]
                                        {
                                          call->arguments.push_back(expression());
                                        });
        expr = std::move(call);
      }
      else if (stream.match(T::Dot))
      {
        if (stream.check(T::TupleIndex))
          expr = std::make_unique<TupleIndexExpr>(std::move(expr), tupleIndex());
        else
          expr = std::make_unique<MemberExpr>(std::move(expr), name());
      }
      else if (stream.match(T::LeftBracket))
      {
        expr = std::make_unique<IndexExpr>(std::move(expr), expression());
        stream.expect(T::RightBracket);
      }
      else
        return expr;
      expr->range = stream.rangeFrom(start);
    }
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
    commaList(T::RightParen,
              [&]
              {
                tuple->elements.push_back(expression());
              });
    tuple->range = stream.rangeFrom(start);
    return tuple;
  }

  std::vector<FieldInit> Parser::initializers(T close)
  {
    std::vector<FieldInit> result;
    fields(close,
           [&]
           {
             const auto start = stream.position();
             auto field = name();
             auto value =
               stream.match(T::Colon) ? expression() : std::make_unique<VariableExpr>(field.text, field.range);
             result.push_back({std::move(field), std::move(value), stream.rangeFrom(start)});
           });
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

  ExprPtr Parser::primary(Context context)
  {
    const auto start = stream.position();
    if (auto value = literal())
      return value;
    if (stream.check(T::LeftParen))
      return parentheses();
    if (stream.check(T::LeftBrace))
      return braceExpression();
    if (stream.check(T::KwIf))
      return ifExpression();
    if (stream.check(T::KwMatch))
      return matchExpression();
    if (stream.match(T::KwSelf))
      return std::make_unique<SelfExpr>(stream.rangeFrom(start));
    if (stream.match(T::LeftBracket))
    {
      auto list = std::make_unique<ListExpr>();
      commaList(T::RightBracket,
                [&]
                {
                  list->elements.push_back(expression());
                });
      list->range = stream.rangeFrom(start);
      return list;
    }
    if (stream.check(T::Pipe))
      return std::make_unique<RecordExpr>(record());
    if (!stream.check(T::Identifier))
      stream.expected("expression");
    auto id = name();
    if (stream.check(T::DoubleColon))
    {
      auto qualified = path(std::move(id));
      if (!stream.check(T::Pipe))
        return std::make_unique<PathExpr>(std::move(qualified));
      auto payload = record();
      return std::make_unique<RecordVariantExpr>(std::move(qualified), std::move(payload), stream.rangeFrom(start));
    }
    if (context == Context::Normal && stream.match(T::LeftBrace))
    {
      auto result = std::make_unique<StructExpr>(std::move(id));
      result->fields = initializers(T::RightBrace);
      result->range = stream.rangeFrom(start);
      return result;
    }
    return std::make_unique<VariableExpr>(std::move(id.text), id.range);
  }

  ExprPtr Parser::ifExpression()
  {
    const auto start = stream.position();
    auto result = std::make_unique<IfExpr>();
    do
    {
      const auto begin = stream.advance().range.begin;
      result->branches.push_back({expression(Context::Header), block(), stream.rangeFrom(begin)});
    } while (stream.check(T::KwElif));
    if (stream.match(T::KwElse))
      result->otherwise = block();
    result->range = stream.rangeFrom(start);
    return result;
  }

  ExprPtr Parser::matchExpression()
  {
    const auto start = stream.expect(T::KwMatch).range.begin;
    auto result = std::make_unique<MatchExpr>(expression(Context::Header));
    stream.expect(T::LeftBrace);
    commaList(T::RightBrace,
              [&]
              {
                const auto begin = stream.position();
                auto binding = pattern();
                ExprPtr guard;
                if (stream.match(T::KwIf))
                  guard = expression();
                stream.expect(T::FatArrow);
                result->arms.push_back({std::move(binding), std::move(guard), expression(), stream.rangeFrom(begin)});
              });
    result->range = stream.rangeFrom(start);
    return result;
  }
}
