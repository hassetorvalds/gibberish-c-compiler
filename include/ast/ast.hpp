#pragma once

#include "ast/statement.hpp"

#include <optional>
#include <utility>
#include <vector>

namespace gibc::ast
{
  struct Param
  {
    Name name;
    TypePtr type;
    bool isMutable;
    SourceRange range;
  };

  struct Receiver
  {
    bool isMutable;
    SourceRange range;
    std::optional<SymbolId> symbol = std::nullopt;
  };

  struct FnItem final : Item
  {
    explicit FnItem(Name name, SourceRange range = {}) : Item(range), name(std::move(name))
    {
    }

    Name name;
    std::optional<Receiver> receiver;
    std::vector<Param> params;
    TypePtr returnType;
    Block body;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct StructItem final : Item
  {
    explicit StructItem(Name name, SourceRange range = {}) : Item(range), name(std::move(name))
    {
    }

    Name name;
    std::vector<Field> fields;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct EnumVariant
  {
    Name name;
    std::unique_ptr<VariantPayloadType> payload;
    SourceRange range;
  };

  struct EnumItem final : Item
  {
    explicit EnumItem(Name name, SourceRange range = {}) : Item(range), name(std::move(name))
    {
    }

    Name name;
    std::vector<EnumVariant> variants;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct ImplItem final : Item
  {
    explicit ImplItem(Name target, SourceRange range = {}) : Item(range), target(std::move(target))
    {
    }

    Name target;
    std::vector<FnItem> functions;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct Program
  {
    std::vector<ItemPtr> items;
    SourceRange range;
  };
}
