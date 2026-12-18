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
    if (!check(T::Range) && !check(T::RangeInclusive))
      return start;
    const auto begin = start->range.begin;
    const bool inclusive = advance().type == T::RangeInclusive;
    auto range = std::make_unique<RangeExpr>(std::move(start), binary(context), inclusive);
    if (match(T::Colon))
      range->step = binary(context);
    if (check(T::Range) || check(T::RangeInclusive))
      fail("range operators cannot be chained");
    range->range = rangeFrom(begin);
    return range;
  }

  ExprPtr Parser::binary(Context context, int minimum)
  {
    const auto start = peek().range.begin;
    auto left = unary(context);
    while (const auto op = binaryOp(peek().type))
    {
      if (op->precedence < minimum)
        break;
      advance();
      // 右侧只吸收更高优先级的运算，同级运算留给本层从左向右处理。
      auto right = binary(context, op->precedence + 1);
      left = std::make_unique<BinaryExpr>(std::move(left), op->op, std::move(right), rangeFrom(start));
      if (op->precedence == comparison)
      {
        const auto next = binaryOp(peek().type);
        if (next && next->precedence == comparison)
          fail("comparison operators cannot be chained");
      }
    }
    return left;
  }

  ExprPtr Parser::unary(Context context)
  {
    const auto start = peek().range.begin;
    if (check(T::Minus) || check(T::Bang))
    {
      const auto op = advance().type == T::Minus ? UnaryOp::Neg : UnaryOp::Not;
      auto operand = unary(context);
      return std::make_unique<UnaryExpr>(op, std::move(operand), rangeFrom(start));
    }
    auto expr = postfix(context);
    while (match(T::KwAs))
    {
      auto target = type();
      expr = std::make_unique<CastExpr>(std::move(expr), std::move(target), rangeFrom(start));
    }
    return expr;
  }

  ExprPtr Parser::postfix(Context context)
  {
    const auto start = peek().range.begin;
    auto expr = primary(context);
    while (true)
    {
      if (match(T::LeftParen))
      {
        auto call = std::make_unique<CallExpr>(std::move(expr));
        call->trailingComma = commaList(T::RightParen,
                                        [&]
                                        {
                                          call->arguments.push_back(expression());
                                        });
        expr = std::move(call);
      }
      else if (match(T::Dot))
      {
        if (check(T::TupleIndex))
          expr = std::make_unique<TupleIndexExpr>(std::move(expr), tupleIndex());
        else
          expr = std::make_unique<MemberExpr>(std::move(expr), name());
      }
      else if (match(T::LeftBracket))
      {
        expr = std::make_unique<IndexExpr>(std::move(expr), expression());
        expect(T::RightBracket);
      }
      else
        return expr;
      expr->range = rangeFrom(start);
    }
  }

  ExprPtr Parser::parentheses()
  {
    const auto start = expect(T::LeftParen).range.begin;
    if (match(T::RightParen))
      return std::make_unique<UnitLiteral>(rangeFrom(start));
    auto first = expression();
    if (!match(T::Comma))
    {
      expect(T::RightParen);
      first->range = rangeFrom(start);
      return first;
    }
    auto tuple = std::make_unique<TupleExpr>();
    tuple->elements.push_back(std::move(first));
    commaList(T::RightParen,
              [&]
              {
                tuple->elements.push_back(expression());
              });
    tuple->range = rangeFrom(start);
    return tuple;
  }

  std::vector<FieldInit> Parser::initializers(T close)
  {
    std::vector<FieldInit> result;
    fields(close,
           [&]
           {
             const auto start = peek().range.begin;
             auto field = name();
             auto value = match(T::Colon) ? expression() : std::make_unique<VariableExpr>(field.text, field.range);
             result.push_back({std::move(field), std::move(value), rangeFrom(start)});
           });
    return result;
  }

  RecordExpr Parser::record()
  {
    const auto start = expect(T::Pipe).range.begin;
    RecordExpr result;
    result.fields = initializers(T::Pipe);
    result.range = rangeFrom(start);
    return result;
  }

  ExprPtr Parser::primary(Context context)
  {
    const auto start = peek().range.begin;
    if (auto value = literal())
      return value;
    if (check(T::LeftParen))
      return parentheses();
    if (check(T::LeftBrace))
      return braceExpression();
    if (check(T::KwIf))
      return ifExpression();
    if (check(T::KwMatch))
      return matchExpression();
    if (match(T::KwSelf))
      return std::make_unique<SelfExpr>(rangeFrom(start));
    if (match(T::LeftBracket))
    {
      auto list = std::make_unique<ListExpr>();
      commaList(T::RightBracket,
                [&]
                {
                  list->elements.push_back(expression());
                });
      list->range = rangeFrom(start);
      return list;
    }
    if (check(T::Pipe))
      return std::make_unique<RecordExpr>(record());
    if (!check(T::Identifier))
      expected("expression");
    auto id = name();
    if (check(T::DoubleColon))
    {
      auto qualified = path(std::move(id));
      if (!check(T::Pipe))
        return std::make_unique<PathExpr>(std::move(qualified));
      auto payload = record();
      return std::make_unique<RecordVariantExpr>(std::move(qualified), std::move(payload), rangeFrom(start));
    }
    if (context == Context::Normal && match(T::LeftBrace))
    {
      auto result = std::make_unique<StructExpr>(std::move(id));
      result->fields = initializers(T::RightBrace);
      result->range = rangeFrom(start);
      return result;
    }
    return std::make_unique<VariableExpr>(std::move(id.text), id.range);
  }

  ExprPtr Parser::ifExpression()
  {
    const auto start = peek().range.begin;
    auto result = std::make_unique<IfExpr>();
    do
    {
      const auto begin = advance().range.begin;
      result->branches.push_back({expression(Context::Header), block(), rangeFrom(begin)});
    } while (check(T::KwElif));
    if (match(T::KwElse))
      result->otherwise = block();
    result->range = rangeFrom(start);
    return result;
  }

  ExprPtr Parser::matchExpression()
  {
    const auto start = expect(T::KwMatch).range.begin;
    auto result = std::make_unique<MatchExpr>(expression(Context::Header));
    expect(T::LeftBrace);
    commaList(T::RightBrace,
              [&]
              {
                const auto begin = peek().range.begin;
                auto binding = pattern();
                ExprPtr guard;
                if (match(T::KwIf))
                  guard = expression();
                expect(T::FatArrow);
                result->arms.push_back({std::move(binding), std::move(guard), expression(), rangeFrom(begin)});
              });
    result->range = rangeFrom(start);
    return result;
  }
}
