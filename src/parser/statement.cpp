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
      case T::ASSIGN:
        return AssignOp::Assign;
      case T::PLUS_ASSIGN:
        return AssignOp::Add;
      case T::MINUS_ASSIGN:
        return AssignOp::Sub;
      case T::STAR_ASSIGN:
        return AssignOp::Mul;
      case T::SLASH_ASSIGN:
        return AssignOp::Div;
      case T::PERCENT_ASSIGN:
        return AssignOp::Mod;
      default:
        return std::nullopt;
      }
    }
  }

  Block Parser::block()
  {
    return blockBody(expect(T::LBRACE).range.begin);
  }

  Block Parser::blockBody(SourceLocation start, Block result)
  {
    while (!check(T::RBRACE) && !atEnd())
    {
      if (auto stmt = keywordStatement())
        result.statements.push_back(std::move(stmt));
      else
      {
        const auto first = peek().type;
        finishExpression(result, first, expression());
      }
    }
    expect(T::RBRACE);
    result.range = rangeFrom(start);
    return result;
  }

  StmtPtr Parser::keywordStatement()
  {
    const auto start = peek().range.begin;
    if (check(T::KW_LET) || check(T::KW_VAR))
    {
      const auto kind = advance().type == T::KW_LET ? BindingKind::Let : BindingKind::Var;
      auto binding = pattern();
      TypePtr annotation;
      if (match(T::COLON))
        annotation = type();
      expect(T::ASSIGN);
      auto initializer = expression();
      expect(T::SEMICOLON);
      auto decl = std::make_unique<DeclStmt>(kind, std::move(binding), std::move(initializer), rangeFrom(start));
      decl->annotation = std::move(annotation);
      return decl;
    }
    if (match(T::KW_WHILE))
    {
      auto condition = expression(Context::Header);
      auto body = block();
      return std::make_unique<WhileStmt>(std::move(condition), std::move(body), rangeFrom(start));
    }
    if (match(T::KW_LOOP))
    {
      auto body = block();
      return std::make_unique<LoopStmt>(std::move(body), rangeFrom(start));
    }
    if (match(T::KW_FOR))
    {
      auto binding = pattern();
      expect(T::KW_IN);
      auto iterable = expression(Context::Header);
      auto body = block();
      return std::make_unique<ForInStmt>(std::move(binding), std::move(iterable), std::move(body), rangeFrom(start));
    }
    if (match(T::KW_RETURN))
    {
      ExprPtr value;
      if (!check(T::SEMICOLON))
        value = expression();
      expect(T::SEMICOLON);
      return std::make_unique<ReturnStmt>(std::move(value), rangeFrom(start));
    }
    if (match(T::KW_BREAK))
    {
      expect(T::SEMICOLON);
      return std::make_unique<BreakStmt>(rangeFrom(start));
    }
    if (match(T::KW_CONTINUE))
    {
      expect(T::SEMICOLON);
      return std::make_unique<ContinueStmt>(rangeFrom(start));
    }
    return nullptr;
  }

  void Parser::finishExpression(Block &body, T first, ExprPtr expr)
  {
    if (check(T::RBRACE))
    {
      body.tail = std::move(expr);
      return;
    }
    const auto start = expr->range.begin;
    if (const auto op = assignmentOp(peek().type))
    {
      advance();
      auto value = expression();
      expect(T::SEMICOLON);
      body.statements.push_back(std::make_unique<AssignStmt>(std::move(expr), *op, std::move(value), rangeFrom(start)));
      return;
    }

    if ((first == T::LBRACE && dynamic_cast<BlockExpr *>(expr.get())) ||
        (first == T::KW_IF && dynamic_cast<IfExpr *>(expr.get())) ||
        (first == T::KW_MATCH && dynamic_cast<MatchExpr *>(expr.get())))
      match(T::SEMICOLON);
    else
      expect(T::SEMICOLON);
    body.statements.push_back(std::make_unique<ExprStmt>(std::move(expr), rangeFrom(start)));
  }

  ExprPtr Parser::braceExpression()
  {
    const auto start = expect(T::LBRACE).range.begin;
    if (match(T::COLON))
    {
      expect(T::RBRACE);
      return std::make_unique<DictExpr>(rangeFrom(start));
    }

    Block body{};
    if (auto stmt = keywordStatement())
      body.statements.push_back(std::move(stmt));
    else if (!check(T::RBRACE) && !atEnd())
    {
      // 冒号紧跟 OrExpr 才是字典，区间后的冒号属于步长。
      const auto first = peek().type;
      auto key = binary(Context::Normal);
      if (check(T::COLON))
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
      expect(T::COLON);
      dict->entries.push_back({std::move(key), expression(), rangeFrom(begin)});
    } while (match(T::COMMA) && !check(T::RBRACE));
    expect(T::RBRACE);
    dict->range = rangeFrom(start);
    return dict;
  }
}
