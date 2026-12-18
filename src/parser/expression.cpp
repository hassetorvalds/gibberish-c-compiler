#include "parser_impl.hpp"

#include "common/diagnostic.hpp"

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
      case T::OR_OR:
        return Operator{BinaryOp::Or, 1};
      case T::AND_AND:
        return Operator{BinaryOp::And, 2};
      case T::LESS:
        return Operator{BinaryOp::Lt, comparison};
      case T::LESS_EQUAL:
        return Operator{BinaryOp::Le, comparison};
      case T::GREATER:
        return Operator{BinaryOp::Gt, comparison};
      case T::GREATER_EQUAL:
        return Operator{BinaryOp::Ge, comparison};
      case T::EQUAL_EQUAL:
        return Operator{BinaryOp::Eq, comparison};
      case T::BANG_EQUAL:
        return Operator{BinaryOp::Ne, comparison};
      case T::PLUS:
        return Operator{BinaryOp::Add, 4};
      case T::MINUS:
        return Operator{BinaryOp::Sub, 4};
      case T::STAR:
        return Operator{BinaryOp::Mul, 5};
      case T::SLASH:
        return Operator{BinaryOp::Div, 5};
      case T::PERCENT:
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
    if (!check(T::RANGE) && !check(T::RANGE_INCLUSIVE))
      return start;
    const auto begin = start->range.begin;
    const bool inclusive = advance().type == T::RANGE_INCLUSIVE;
    auto range = std::make_unique<RangeExpr>(std::move(start), binary(context), inclusive);
    if (match(T::COLON))
      range->step = binary(context);
    if (check(T::RANGE) || check(T::RANGE_INCLUSIVE))
      throw Diagnostic(Stage::Parser, peek().range.begin, "range operators cannot be chained");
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
          throw Diagnostic(Stage::Parser, peek().range.begin, "comparison operators cannot be chained");
      }
    }
    return left;
  }

  ExprPtr Parser::unary(Context context)
  {
    const auto start = peek().range.begin;
    if (check(T::MINUS) || check(T::BANG))
    {
      const auto op = advance().type == T::MINUS ? UnaryOp::Neg : UnaryOp::Not;
      auto operand = unary(context);
      return std::make_unique<UnaryExpr>(op, std::move(operand), rangeFrom(start));
    }
    auto expr = postfix(context);
    while (match(T::KW_AS))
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
      if (match(T::LPAREN))
      {
        auto call = std::make_unique<CallExpr>(std::move(expr));
        call->trailingComma = commaList(T::RPAREN,
                                        [&]
                                        {
                                          call->arguments.push_back(expression());
                                        });
        expr = std::move(call);
      }
      else if (match(T::DOT))
      {
        if (check(T::TUPLE_INDEX))
          expr = std::make_unique<TupleIndexExpr>(std::move(expr), tupleIndex());
        else
          expr = std::make_unique<MemberExpr>(std::move(expr), name());
      }
      else if (match(T::LBRACKET))
      {
        expr = std::make_unique<IndexExpr>(std::move(expr), expression());
        expect(T::RBRACKET);
      }
      else
        return expr;
      expr->range = rangeFrom(start);
    }
  }

  ExprPtr Parser::parentheses()
  {
    const auto start = expect(T::LPAREN).range.begin;
    if (match(T::RPAREN))
      return std::make_unique<UnitLiteral>(rangeFrom(start));
    auto first = expression();
    if (!match(T::COMMA))
    {
      expect(T::RPAREN);
      first->range = rangeFrom(start);
      return first;
    }
    auto tuple = std::make_unique<TupleExpr>();
    tuple->elements.push_back(std::move(first));
    commaList(T::RPAREN,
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
             auto value = match(T::COLON) ? expression() : std::make_unique<VariableExpr>(field.text, field.range);
             result.push_back({std::move(field), std::move(value), rangeFrom(start)});
           });
    return result;
  }

  RecordExpr Parser::record()
  {
    const auto start = expect(T::PIPE).range.begin;
    RecordExpr result;
    result.fields = initializers(T::PIPE);
    result.range = rangeFrom(start);
    return result;
  }

  ExprPtr Parser::primary(Context context)
  {
    const auto start = peek().range.begin;
    if (auto value = literal())
      return value;
    if (check(T::LPAREN))
      return parentheses();
    if (check(T::LBRACE))
      return braceExpression();
    if (check(T::KW_IF))
      return ifExpression();
    if (check(T::KW_MATCH))
      return matchExpression();
    if (match(T::KW_SELF))
      return std::make_unique<SelfExpr>(rangeFrom(start));
    if (match(T::LBRACKET))
    {
      auto list = std::make_unique<ListExpr>();
      commaList(T::RBRACKET,
                [&]
                {
                  list->elements.push_back(expression());
                });
      list->range = rangeFrom(start);
      return list;
    }
    if (check(T::PIPE))
      return std::make_unique<RecordExpr>(record());
    if (!check(T::IDENTIFIER))
      expected("expression");
    auto id = name();
    if (check(T::DOUBLE_COLON))
    {
      auto qualified = path(std::move(id));
      if (!check(T::PIPE))
        return std::make_unique<PathExpr>(std::move(qualified));
      auto payload = record();
      return std::make_unique<RecordVariantExpr>(std::move(qualified), std::move(payload), rangeFrom(start));
    }
    if (context == Context::Normal && match(T::LBRACE))
    {
      auto result = std::make_unique<StructExpr>(std::move(id));
      result->fields = initializers(T::RBRACE);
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
    } while (check(T::KW_ELIF));
    if (match(T::KW_ELSE))
      result->otherwise = block();
    result->range = rangeFrom(start);
    return result;
  }

  ExprPtr Parser::matchExpression()
  {
    const auto start = expect(T::KW_MATCH).range.begin;
    auto result = std::make_unique<MatchExpr>(expression(Context::Header));
    expect(T::LBRACE);
    commaList(T::RBRACE,
              [&]
              {
                const auto begin = peek().range.begin;
                auto binding = pattern();
                ExprPtr guard;
                if (match(T::KW_IF))
                  guard = expression();
                expect(T::FAT_ARROW);
                result->arms.push_back({std::move(binding), std::move(guard), expression(), rangeFrom(begin)});
              });
    result->range = rangeFrom(start);
    return result;
  }
}
