#include "parser_impl.hpp"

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

  StmtPtr Parser::keywordStatement()
  {
    const auto start = stream.position();
    if (stream.check(T::KwLet) || stream.check(T::KwVar))
    {
      const auto kind = stream.advance().type == T::KwLet ? BindingKind::Let : BindingKind::Var;
      auto binding = pattern();
      TypePtr annotation;
      if (stream.match(T::Colon))
        annotation = type();
      stream.expect(T::Assign);
      auto initializer = expression();
      stream.expect(T::Semicolon);
      auto decl = std::make_unique<DeclStmt>(kind, std::move(binding), std::move(initializer), stream.rangeFrom(start));
      decl->annotation = std::move(annotation);
      return decl;
    }
    if (stream.match(T::KwWhile))
    {
      auto condition = expression(ExprContext::Header);
      auto body = block();
      return std::make_unique<WhileStmt>(std::move(condition), std::move(body), stream.rangeFrom(start));
    }
    if (stream.match(T::KwLoop))
    {
      auto body = block();
      return std::make_unique<LoopStmt>(std::move(body), stream.rangeFrom(start));
    }
    if (stream.match(T::KwFor))
    {
      auto binding = pattern();
      stream.expect(T::KwIn);
      auto iterable = expression(ExprContext::Header);
      auto body = block();
      return std::make_unique<ForInStmt>(std::move(binding), std::move(iterable), std::move(body),
                                         stream.rangeFrom(start));
    }
    if (stream.match(T::KwReturn))
    {
      ExprPtr value;
      if (!stream.check(T::Semicolon))
        value = expression();
      stream.expect(T::Semicolon);
      return std::make_unique<ReturnStmt>(std::move(value), stream.rangeFrom(start));
    }
    if (stream.match(T::KwBreak))
    {
      stream.expect(T::Semicolon);
      return std::make_unique<BreakStmt>(stream.rangeFrom(start));
    }
    if (stream.match(T::KwContinue))
    {
      stream.expect(T::Semicolon);
      return std::make_unique<ContinueStmt>(stream.rangeFrom(start));
    }
    return nullptr;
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
    if (const auto op = stream.atEnd() ? std::nullopt : assignmentOp(stream.peek().type))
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
