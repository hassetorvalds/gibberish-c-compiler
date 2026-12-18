#pragma once

#include "ast/literal.hpp"

#include <utility>
#include <vector>

namespace gibc::ast
{
  // 裸名字始终引入新绑定。
  struct BindingPattern final : Pattern
  {
    explicit BindingPattern(Name name) : Pattern(name.range), name(std::move(name))
    {
    }

    Name name;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct WildcardPattern final : Pattern
  {
    using Pattern::Pattern;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct LiteralPattern final : Pattern
  {
    explicit LiteralPattern(std::unique_ptr<Literal> literal)
      : Pattern(literal ? literal->range : SourceRange{}), literal(std::move(literal))
    {
    }

    std::unique_ptr<Literal> literal;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct NegativePattern final : Pattern
  {
    explicit NegativePattern(std::unique_ptr<NumericLiteral> number, SourceRange range = {})
      : Pattern(range), number(std::move(number))
    {
    }

    std::unique_ptr<NumericLiteral> number;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct FieldPattern
  {
    Name field;
    PatternPtr binding; // 简写 x 展开为 x: x，字段和新绑定分别解析
    SourceRange range;
  };

  // E::V() 与 E::V |:| 分别使用空位置模式和空记录模式。
  struct VariantPayloadPattern : Pattern
  {
    using Pattern::Pattern;
  };

  struct TuplePattern final : VariantPayloadPattern
  {
    using VariantPayloadPattern::VariantPayloadPattern;
    std::vector<PatternPtr> elements;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct RecordPattern final : VariantPayloadPattern
  {
    using VariantPayloadPattern::VariantPayloadPattern;
    std::vector<FieldPattern> fields;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct StructPattern final : Pattern
  {
    explicit StructPattern(Name type, SourceRange range = {}) : Pattern(range), type(std::move(type))
    {
    }

    Name type;
    std::vector<FieldPattern> fields;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct VariantPattern final : Pattern
  {
    explicit VariantPattern(QualifiedPath path, std::unique_ptr<VariantPayloadPattern> payload, SourceRange range = {})
      : Pattern(range), path(std::move(path)), payload(std::move(payload))
    {
    }

    QualifiedPath path;
    std::unique_ptr<VariantPayloadPattern> payload;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };
}
