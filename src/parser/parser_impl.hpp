#pragma once

#include "parser/parser.hpp"
#include "parser/token_stream.hpp"

namespace gibc::parser
{
  using T = lexer::TokenType;

  // next() 消费分隔符和结束符，元素由对应的语法规则读取。
  class CommaList
  {
  public:
    CommaList(TokenStream &stream, T close) : stream(stream), close(close)
    {
    }

    bool next();
    bool trailingComma() const
    {
      return trailing;
    }

  private:
    TokenStream &stream;
    T close;
    bool first = true;
    bool trailing = false;
  };

  enum class Precedence
  {
    Lowest,
    LogicalOr,
    LogicalAnd,
    Comparison,
    Additive,
    Multiplicative
  };

  enum class Semicolon
  {
    Required,
    Optional
  };

  // 只有独立的块、if 和 match 可以省略分号。分组和运算会构成新的表达式。
  struct ParsedExpr
  {
    ast::ExprPtr node;
    Semicolon semicolon = Semicolon::Required;
  };

  class Parser
  {
  public:
    explicit Parser(const std::vector<lexer::Token> &tokens) : stream(tokens)
    {
    }
    Parser(const std::vector<lexer::Token> &&) = delete;

    ast::Program program();

  private:
    TokenStream stream;

    ast::Name name();
    ast::QualifiedPath path(ast::Name owner);
    CommaList fields(T close);

    enum class FunctionScope
    {
      TopLevel,
      Impl
    };
    ast::ItemPtr item();
    ast::ItemPtr structItem();
    ast::ItemPtr enumItem();
    ast::ItemPtr implItem();
    ast::FnItem function(FunctionScope scope);

    ast::TypePtr type();
    ast::TypePtr containerType();
    std::unique_ptr<ast::VariantPayloadType> payloadType();
    std::vector<ast::Field> typeFields(T close);

    enum class PatternContext
    {
      Standalone,
      Variant
    };
    ast::PatternPtr pattern();
    std::unique_ptr<ast::VariantPayloadPattern> payloadPattern(PatternContext context);
    std::vector<ast::FieldPattern> patternFields(T close);

    ast::Block block();
    ast::Block blockBody(SourceLocation start, ast::Block result = {});
    ast::StmtPtr keywordStatement();
    void finishExpression(ast::Block &body, ParsedExpr head);
    ParsedExpr braceExpression();
    ast::ExprPtr dictionary(SourceLocation start, ast::ExprPtr first);

    // 控制流头部的左花括号属于后面的块，括号内部恢复正常表达式规则。
    enum class ExprContext
    {
      Normal,
      Header
    };
    ast::ExprPtr expression(ExprContext context = ExprContext::Normal);
    ParsedExpr rangeSuffix(ParsedExpr start, ExprContext context);
    ParsedExpr binary(ExprContext context, Precedence parent = Precedence::Lowest);
    ParsedExpr unary(ExprContext context);
    ParsedExpr postfix(ExprContext context);
    ParsedExpr primary(ExprContext context);
    ast::ExprPtr namedExpression(ExprContext context);
    ast::ExprPtr parentheses();
    ast::ExprPtr listExpression();
    ast::ExprPtr ifExpression();
    ast::ExprPtr matchExpression();
    std::vector<ast::FieldInit> initializers(T close);
    ast::RecordExpr record();

    std::unique_ptr<ast::NumericLiteral> number();
    std::unique_ptr<ast::Literal> literal();
    std::size_t tupleIndex();
  };
}
