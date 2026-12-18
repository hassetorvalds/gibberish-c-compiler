#pragma once

#include "ast/ast.hpp"
#include "lexer/token.hpp"

#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

namespace gibc::parser
{
  // 输入包含末尾 EOF，返回的 AST 独立于 Token 序列。
  ast::Program parse(const std::vector<lexer::Token> &tokens);

  class Parser
  {
    friend ast::Program parse(const std::vector<lexer::Token> &tokens);

    using T = lexer::TokenType;

    // 只借用本次解析的输入。拆分 >= 时，待消费的赋值号保留到下一次拆分。
    class TokenStream
    {
    public:
      explicit TokenStream(const std::vector<lexer::Token> &tokens);

      const lexer::Token &peek(std::size_t ahead = 0) const;
      bool atEnd() const;
      bool check(lexer::TokenType type) const;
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
      lexer::Token assignment{T::Assign, "=", {}};
      bool split = false;
    };

    explicit Parser(const std::vector<lexer::Token> &tokens) : stream(tokens)
    {
    }

    TokenStream stream;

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

    ast::Program program();
    ast::Name name();
    ast::QualifiedPath path(ast::Name owner);
    CommaList fields(T close);

    // 顶层项和方法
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

    // 类型
    ast::TypePtr type();
    ast::TypePtr containerType();
    std::unique_ptr<ast::VariantPayloadType> payloadType();
    std::vector<ast::Field> typeFields(T close);

    // 模式
    enum class PatternContext
    {
      Standalone,
      Variant
    };

    ast::PatternPtr pattern();
    std::unique_ptr<ast::VariantPayloadPattern> payloadPattern(PatternContext context);
    std::vector<ast::FieldPattern> patternFields(T close);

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

    // 块与语句
    ast::Block block();
    ast::Block blockBody(SourceLocation start, ast::Block result = {});
    ast::StmtPtr keywordStatement();
    void finishExpression(ast::Block &body, ParsedExpr head);
    ParsedExpr braceExpression();
    ast::ExprPtr dictionary(SourceLocation start, ast::ExprPtr first);

    enum class Precedence
    {
      Lowest,
      LogicalOr,
      LogicalAnd,
      Comparison,
      Additive,
      Multiplicative
    };

    struct BinaryOperator
    {
      ast::BinaryOp op;
      Precedence precedence;
    };

    // 控制流头部的左花括号属于后面的块，括号内部恢复正常表达式规则。
    enum class ExprContext
    {
      Normal,
      Header
    };

    static std::optional<BinaryOperator> binaryOp(T token);
    ast::ExprPtr expression(ExprContext context = ExprContext::Normal);
    ParsedExpr rangeSuffix(ParsedExpr start, ExprContext context);
    ParsedExpr binary(ExprContext context, Precedence parent = Precedence::Lowest);
    ParsedExpr unary(ExprContext context);
    ParsedExpr postfix(ExprContext context);

    // 基本表达式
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
  };
}
