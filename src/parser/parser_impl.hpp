#pragma once

#include "parser/parser.hpp"

#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

namespace gibc::parser
{
  // 借用输入序列，维护读取位置和拆分 >= 后待消费的赋值号。
  class TokenStream
  {
  public:
    explicit TokenStream(const std::vector<lexer::Token> &tokens);

    bool atEnd() const;
    bool check(lexer::TokenType type, std::size_t ahead = 0) const;
    // 调用方保证前瞻位置仍在序列内。
    const lexer::Token &peek(std::size_t ahead = 0) const;
    const lexer::Token &advance();
    bool match(lexer::TokenType type);
    const lexer::Token &expect(lexer::TokenType type);
    void expectTypeClose();

    SourceLocation position() const;
    SourceRange rangeFrom(SourceLocation start) const;
    [[noreturn]] void expected(std::string_view what) const;
    [[noreturn]] void fail(std::string_view message) const;
    [[noreturn]] static void fail(SourceLocation position, std::string_view message);

  private:
    const std::vector<lexer::Token> &tokens;
    std::size_t index = 0;
    lexer::Token assignment{lexer::TokenType::Assign, "=", {}};
    bool split = false;
  };

  // next() 消费分隔符和结束符，元素由对应的语法规则读取。
  class CommaList
  {
  public:
    CommaList(TokenStream &stream, lexer::TokenType close);

    bool next();
    bool trailingComma() const;

  private:
    TokenStream &stream;
    lexer::TokenType close;
    bool first = true;
    bool trailing = false;
  };

  class Parser
  {
  public:
    explicit Parser(const std::vector<lexer::Token> &tokens);

    ast::Program program();

  private:
    using T = lexer::TokenType;

    enum class FunctionScope
    {
      TopLevel,
      Impl
    };

    enum class PatternContext
    {
      Standalone,
      Variant
    };

    enum class ExprContext
    {
      Normal,
      Header
    };

    enum class Semicolon
    {
      Required,
      Optional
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

    struct ParsedExpr
    {
      ast::ExprPtr node;
      Semicolon semicolon = Semicolon::Required;
    };

    struct BinaryOperator
    {
      ast::BinaryOp op;
      Precedence precedence;
    };

    // 名称与字段列表
    ast::Name name();
    ast::QualifiedPath path(ast::Name owner);
    CommaList fields(T close);

    // 顶层项和方法
    ast::ItemPtr item();
    ast::ItemPtr structItem();
    ast::ItemPtr enumItem();
    ast::ItemPtr implItem();
    ast::FnItem function(FunctionScope scope);

    // 类型
    ast::TypePtr type();
    ast::TypePtr containerType();
    std::unique_ptr<ast::VariantPayloadType> payloadType();
    std::vector<ast::Field> typeFields(T close);

    // 模式
    ast::PatternPtr pattern();
    std::unique_ptr<ast::VariantPayloadPattern> payloadPattern(PatternContext context);
    std::vector<ast::FieldPattern> patternFields(T close);

    // 块与语句
    ast::Block block();
    ast::Block blockBody(SourceLocation start, ast::Block result = {});
    ast::StmtPtr keywordStatement();
    void finishExpression(ast::Block &body, ParsedExpr head);
    ParsedExpr braceExpression();
    ast::ExprPtr dictionary(SourceLocation start, ast::ExprPtr first);

    // 表达式与运算符
    static std::optional<BinaryOperator> binaryOp(T token);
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

    // 字面量和元组下标
    std::unique_ptr<ast::NumericLiteral> number();
    std::unique_ptr<ast::Literal> literal();
    std::size_t tupleIndex();

    TokenStream stream;
  };
}
