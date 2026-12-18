#include "parser/parser.hpp"

namespace gibc::parser
{
  using namespace ast;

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
}
