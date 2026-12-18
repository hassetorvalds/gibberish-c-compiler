#pragma once

#include "ast/node.hpp"

#include <cstdint>
#include <utility>

namespace gibc::ast
{
  struct Literal : Expr
  {
    using Expr::Expr;
  };

  struct NumericLiteral : Literal
  {
    using Literal::Literal;
  };

  struct IntegerLiteral final : NumericLiteral
  {
    explicit IntegerLiteral(std::uint64_t value, SourceRange range = {}) : NumericLiteral(range), value(value)
    {
    }

    std::uint64_t value;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct FloatLiteral final : NumericLiteral
  {
    explicit FloatLiteral(double value, SourceRange range = {}) : NumericLiteral(range), value(value)
    {
    }

    double value;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct BoolLiteral final : Literal
  {
    explicit BoolLiteral(bool value, SourceRange range = {}) : Literal(range), value(value)
    {
    }

    bool value;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct CharLiteral final : Literal
  {
    explicit CharLiteral(char32_t value, SourceRange range = {}) : Literal(range), value(value)
    {
    }

    char32_t value;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct StringLiteral final : Literal
  {
    explicit StringLiteral(std::string value, SourceRange range = {}) : Literal(range), value(std::move(value))
    {
    }

    std::string value;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct UnitLiteral final : Expr
  {
    using Expr::Expr;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };
}
