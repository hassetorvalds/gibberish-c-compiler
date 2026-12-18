#pragma once

#include "ast/visitor.hpp"
#include "common/source.hpp"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>

namespace gibc::ast
{
  // 所有多态节点共享源码范围。每个子节点由父节点独占。
  struct Node
  {
    explicit Node(SourceRange range = {}) : range(range)
    {
    }

    virtual ~Node() = default;
    virtual void accept(Visitor &visitor) const = 0;

    SourceRange range;
  };

  struct Type : Node
  {
    using Node::Node;
  };

  struct Expr : Node
  {
    using Node::Node;
  };

  struct Pattern : Node
  {
    using Node::Node;
  };

  struct Stmt : Node
  {
    using Node::Node;
  };

  struct Item : Node
  {
    using Node::Node;
  };

  using TypePtr = std::unique_ptr<Type>;
  using ExprPtr = std::unique_ptr<Expr>;
  using PatternPtr = std::unique_ptr<Pattern>;
  using StmtPtr = std::unique_ptr<Stmt>;
  using ItemPtr = std::unique_ptr<Item>;

  // 名称解析前 symbol 为空。保留标识符本身的位置，便于精确诊断。
  using SymbolId = std::size_t;

  struct Name
  {
    std::string text;
    SourceRange range;
    std::optional<SymbolId> symbol = std::nullopt;
  };

  struct QualifiedPath
  {
    Name owner;
    Name member;
    SourceRange range;
  };
}
