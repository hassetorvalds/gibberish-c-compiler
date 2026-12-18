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
    return blockBody(stream.expect(T::LeftBrace).range.begin);
  }

  Block Parser::blockBody(SourceLocation start, Block result)
  {
    while (!stream.check(T::RightBrace) && !stream.atEnd())
    {
      if (auto stmt = keywordStatement())
        result.statements.push_back(std::move(stmt));
      else
      {
        const auto first = stream.peek().type;
        finishExpression(result, first, expression());
      }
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
      auto condition = expression(Context::Header);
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
      auto iterable = expression(Context::Header);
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

  void Parser::finishExpression(Block &body, T first, ExprPtr expr)
  {
    if (stream.check(T::RightBrace))
    {
      body.tail = std::move(expr);
      return;
    }
    const auto start = expr->range.begin;
    if (const auto op = assignmentOp(stream.peek().type))
    {
      stream.advance();
      auto value = expression();
      stream.expect(T::Semicolon);
      body.statements.push_back(
        std::make_unique<AssignStmt>(std::move(expr), *op, std::move(value), stream.rangeFrom(start)));
      return;
    }

    if ((first == T::LeftBrace && dynamic_cast<BlockExpr *>(expr.get())) ||
        (first == T::KwIf && dynamic_cast<IfExpr *>(expr.get())) ||
        (first == T::KwMatch && dynamic_cast<MatchExpr *>(expr.get())))
      stream.match(T::Semicolon);
    else
      stream.expect(T::Semicolon);
    body.statements.push_back(std::make_unique<ExprStmt>(std::move(expr), stream.rangeFrom(start)));
  }

  ExprPtr Parser::braceExpression()
  {
    const auto start = stream.expect(T::LeftBrace).range.begin;
    if (stream.match(T::Colon))
    {
      stream.expect(T::RightBrace);
      return std::make_unique<DictExpr>(stream.rangeFrom(start));
    }

    Block body{};
    if (auto stmt = keywordStatement())
      body.statements.push_back(std::move(stmt));
    else if (!stream.check(T::RightBrace) && !stream.atEnd())
    {
      // 冒号紧跟 OrExpr 才是字典，区间后的冒号属于步长。
      const auto first = stream.peek().type;
      auto key = binary(Context::Normal);
      if (stream.check(T::Colon))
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
      stream.expect(T::Colon);
      dict->entries.push_back({std::move(key), expression(), stream.rangeFrom(begin)});
    } while (stream.match(T::Comma) && !stream.check(T::RightBrace));
    stream.expect(T::RightBrace);
    dict->range = stream.rangeFrom(start);
    return dict;
  }
}
