#pragma once

#include "ast/node.hpp"

#include <utility>
#include <vector>

namespace gibc::ast
{
  enum class SimpleType
  {
    I32,
    U32,
    I64,
    F64,
    Bool,
    Char,
    Str,
    Unit
  };

  struct BuiltinType final : Type
  {
    explicit BuiltinType(SimpleType kind, SourceRange range = {}) : Type(range), kind(kind)
    {
    }

    SimpleType kind;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct NamedType final : Type
  {
    explicit NamedType(Name name) : Type(name.range), name(std::move(name))
    {
    }

    Name name;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct ListType final : Type
  {
    explicit ListType(TypePtr element, SourceRange range = {}) : Type(range), element(std::move(element))
    {
    }

    TypePtr element;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct DictType final : Type
  {
    explicit DictType(TypePtr key, TypePtr value, SourceRange range = {})
      : Type(range), key(std::move(key)), value(std::move(value))
    {
    }

    TypePtr key;
    TypePtr value;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct Field
  {
    Name name;
    TypePtr type;
    SourceRange range;
  };

  // 枚举载荷只允许位置字段或具名字段。
  struct VariantPayloadType : Type
  {
    using Type::Type;
  };

  struct TupleType final : VariantPayloadType
  {
    using VariantPayloadType::VariantPayloadType;
    std::vector<TypePtr> elements;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct RecordType final : VariantPayloadType
  {
    using VariantPayloadType::VariantPayloadType;
    std::vector<Field> fields;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };
}
