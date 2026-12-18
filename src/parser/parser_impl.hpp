#pragma once

#include "parser/parser.hpp"
#include "parser/token_stream.hpp"

namespace gibc::parser
{
  using T = TokenType;

  // 解析器只借用 Token。每个产生式在消费完最后一个符号后记录范围。
  class Parser : private TokenStream
  {
  public:
    using TokenStream::TokenStream;
    ast::Program program();

  private:
    SourceRange rangeFrom(SourceLocation start) const
    {
      return {start, previousEnd()};
    }

    [[noreturn]] void expected(const char *what) const;
    ast::Name name();
    ast::QualifiedPath path(ast::Name owner);

    // 读取到并消费结束符，返回非空列表是否以逗号结尾。
    template <class Read> bool commaList(T close, Read read)
    {
      while (!check(close))
      {
        read();
        if (!match(T::COMMA))
        {
          expect(close);
          return false;
        }
        if (match(close))
          return true;
      }
      advance();
      return false;
    }

    // 结构体用 {} 表示空字段，记录用 |:|。
    template <class Read> void fields(T close, Read read)
    {
      if (close == T::PIPE)
      {
        if (match(T::COLON))
        {
          expect(close);
          return;
        }
        if (check(close))
          expected("field or ':'");
      }
      commaList(close, read);
    }

    ast::ItemPtr item();
    ast::FnItem function(bool inImpl);
    ast::TypePtr type();
    std::unique_ptr<ast::VariantPayloadType> payloadType();
    std::vector<ast::Field> typeFields(T close);

    ast::PatternPtr pattern();
    std::unique_ptr<ast::VariantPayloadPattern> payloadPattern(bool variant);
    std::vector<ast::FieldPattern> patternFields(T close);

    ast::Block block();
    ast::Block blockBody(SourceLocation start, ast::Block result = {});
    ast::StmtPtr keywordStatement();
    void finishExpression(ast::Block &body, T first, ast::ExprPtr expr);

    // 控制流头部的左花括号属于后面的块，括号内部恢复正常表达式规则。
    enum class Context
    {
      Normal,
      Header
    };
    ast::ExprPtr expression(Context context = Context::Normal);
    ast::ExprPtr rangeSuffix(ast::ExprPtr start, Context context);
    ast::ExprPtr binary(Context context, int minimum = 1);
    ast::ExprPtr unary(Context context);
    ast::ExprPtr postfix(Context context);
    ast::ExprPtr primary(Context context);
    ast::ExprPtr parentheses();
    ast::ExprPtr braceExpression();
    ast::ExprPtr dictionary(SourceLocation start, ast::ExprPtr first);
    ast::ExprPtr ifExpression();
    ast::ExprPtr matchExpression();
    std::vector<ast::FieldInit> initializers(T close);
    ast::RecordExpr record();

    std::unique_ptr<ast::NumericLiteral> number();
    std::unique_ptr<ast::Literal> literal();
    std::size_t tupleIndex();
  };
}
