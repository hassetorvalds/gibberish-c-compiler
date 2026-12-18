#include "parser_impl.hpp"

namespace gibc::parser
{
  using namespace ast;

  namespace
  {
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
    return blockBody(expect(T::LeftBrace).range.begin);
  }

  Block Parser::blockBody(SourceLocation start, Block result)
  {
    while (!check(T::RightBrace) && !atEnd())
    {
      if (auto stmt = keywordStatement())
        result.statements.push_back(std::move(stmt));
      else
      {
        const auto first = peek().type;
        finishExpression(result, first, expression());
      }
    }
    expect(T::RightBrace);
    result.range = rangeFrom(start);
    return result;
  }

  StmtPtr Parser::keywordStatement()
  {
    const auto start = peek().range.begin;
    if (check(T::KwLet) || check(T::KwVar))
    {
      const auto kind = advance().type == T::KwLet ? BindingKind::Let : BindingKind::Var;
      auto binding = pattern();
      TypePtr annotation;
      if (match(T::Colon))
        annotation = type();
      expect(T::Assign);
      auto initializer = expression();
      expect(T::Semicolon);
      auto decl = std::make_unique<DeclStmt>(kind, std::move(binding), std::move(initializer), rangeFrom(start));
      decl->annotation = std::move(annotation);
      return decl;
    }
    if (match(T::KwWhile))
    {
      auto condition = expression(Context::Header);
      auto body = block();
      return std::make_unique<WhileStmt>(std::move(condition), std::move(body), rangeFrom(start));
    }
    if (match(T::KwLoop))
    {
      auto body = block();
      return std::make_unique<LoopStmt>(std::move(body), rangeFrom(start));
    }
    if (match(T::KwFor))
    {
      auto binding = pattern();
      expect(T::KwIn);
      auto iterable = expression(Context::Header);
      auto body = block();
      return std::make_unique<ForInStmt>(std::move(binding), std::move(iterable), std::move(body), rangeFrom(start));
    }
    if (match(T::KwReturn))
    {
      ExprPtr value;
      if (!check(T::Semicolon))
        value = expression();
      expect(T::Semicolon);
      return std::make_unique<ReturnStmt>(std::move(value), rangeFrom(start));
    }
    if (match(T::KwBreak))
    {
      expect(T::Semicolon);
      return std::make_unique<BreakStmt>(rangeFrom(start));
    }
    if (match(T::KwContinue))
    {
      expect(T::Semicolon);
      return std::make_unique<ContinueStmt>(rangeFrom(start));
    }
    return nullptr;
  }

  void Parser::finishExpression(Block &body, T first, ExprPtr expr)
  {
    if (check(T::RightBrace))
    {
      body.tail = std::move(expr);
      return;
    }
    const auto start = expr->range.begin;
    if (const auto op = assignmentOp(peek().type))
    {
      advance();
      auto value = expression();
      expect(T::Semicolon);
      body.statements.push_back(std::make_unique<AssignStmt>(std::move(expr), *op, std::move(value), rangeFrom(start)));
      return;
    }

    if ((first == T::LeftBrace && dynamic_cast<BlockExpr *>(expr.get())) ||
        (first == T::KwIf && dynamic_cast<IfExpr *>(expr.get())) ||
        (first == T::KwMatch && dynamic_cast<MatchExpr *>(expr.get())))
      match(T::Semicolon);
    else
      expect(T::Semicolon);
    body.statements.push_back(std::make_unique<ExprStmt>(std::move(expr), rangeFrom(start)));
  }

  ExprPtr Parser::braceExpression()
  {
    const auto start = expect(T::LeftBrace).range.begin;
    if (match(T::Colon))
    {
      expect(T::RightBrace);
      return std::make_unique<DictExpr>(rangeFrom(start));
    }

    Block body{};
    if (auto stmt = keywordStatement())
      body.statements.push_back(std::move(stmt));
    else if (!check(T::RightBrace) && !atEnd())
    {
      // 冒号紧跟 OrExpr 才是字典，区间后的冒号属于步长。
      const auto first = peek().type;
      auto key = binary(Context::Normal);
      if (check(T::Colon))
        return dictionary(start, std::move(key));
      finishExpression(body, first, rangeSuffix(std::move(key), Context::Normal));
    }
    return std::make_unique<BlockExpr>(blockBody(start, std::move(body)));
  }

  ExprPtr Parser::dictionary(SourceLocation start, ExprPtr first)
  {
    auto dict = std::make_unique<DictExpr>();
    do
    {
      auto key = first ? std::move(first) : binary(Context::Normal);
      const auto begin = key->range.begin;
      expect(T::Colon);
      dict->entries.push_back({std::move(key), expression(), rangeFrom(begin)});
    } while (match(T::Comma) && !check(T::RightBrace));
    expect(T::RightBrace);
    dict->range = rangeFrom(start);
    return dict;
  }
}
