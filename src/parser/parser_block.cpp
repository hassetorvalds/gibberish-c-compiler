#include "parser/parser.hpp"

namespace gibc::parser
{
  using namespace ast;

  namespace
  {
    using T = lexer::TokenType;

    std::optional<AssignOp> assignmentOp(T token)
    {
      switch (token)
      {
      case T::Assign:
        return AssignOp::Assign;
      case T::PlusAssign:
        return AssignOp::Add;
      case T::MinusAssign:
        return AssignOp::Sub;
      case T::StarAssign:
        return AssignOp::Mul;
      case T::SlashAssign:
        return AssignOp::Div;
      case T::PercentAssign:
        return AssignOp::Mod;
      default:
        return std::nullopt;
      }
    }
  }

  Block Parser::block()
  {
    return blockBody(stream.expect(T::LeftBrace).range.begin);
  }

  Block Parser::blockBody(SourceLocation start, Block result)
  {
    while (!stream.check(T::RightBrace) && !stream.atEnd())
    {
      if (auto stmt = keywordStatement())
        result.statements.push_back(std::move(stmt));
      else
        finishExpression(result, binary(ExprContext::Normal));
    }
    stream.expect(T::RightBrace);
    result.range = stream.rangeFrom(start);
    return result;
  }

  void Parser::finishExpression(Block &body, ParsedExpr head)
  {
    auto expr = rangeSuffix(std::move(head), ExprContext::Normal);
    if (stream.check(T::RightBrace))
    {
      body.tail = std::move(expr.node);
      return;
    }
    const auto start = expr.node->range.begin;
    if (const auto op = assignmentOp(stream.peek().type))
    {
      stream.advance();
      auto value = expression();
      stream.expect(T::Semicolon);
      body.statements.push_back(
        std::make_unique<AssignStmt>(std::move(expr.node), *op, std::move(value), stream.rangeFrom(start)));
      return;
    }

    if (expr.semicolon == Semicolon::Optional)
      stream.match(T::Semicolon);
    else
      stream.expect(T::Semicolon);
    body.statements.push_back(std::make_unique<ExprStmt>(std::move(expr.node), stream.rangeFrom(start)));
  }

  Parser::ParsedExpr Parser::braceExpression()
  {
    const auto start = stream.expect(T::LeftBrace).range.begin;
    if (stream.match(T::Colon))
    {
      stream.expect(T::RightBrace);
      return {std::make_unique<DictExpr>(stream.rangeFrom(start))};
    }

    Block body{};
    if (auto stmt = keywordStatement())
      body.statements.push_back(std::move(stmt));
    else if (!stream.check(T::RightBrace) && !stream.atEnd())
    {
      // 冒号紧跟 OrExpr 才是字典，区间后的冒号属于步长。
      auto key = binary(ExprContext::Normal);
      if (stream.check(T::Colon))
        return {dictionary(start, std::move(key.node))};
      finishExpression(body, std::move(key));
    }
    return {std::make_unique<BlockExpr>(blockBody(start, std::move(body))), Semicolon::Optional};
  }

  ExprPtr Parser::dictionary(SourceLocation start, ExprPtr first)
  {
    auto dict = std::make_unique<DictExpr>();
    CommaList entries(stream, T::RightBrace);
    while (entries.next())
    {
      auto key = first ? std::move(first) : binary(ExprContext::Normal).node;
      const auto begin = key->range.begin;
      stream.expect(T::Colon);
      dict->entries.push_back({std::move(key), expression(), stream.rangeFrom(begin)});
    }
    dict->range = stream.rangeFrom(start);
    return dict;
  }
}
