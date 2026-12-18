#pragma once

#include "ast/expression.hpp"

#include <utility>

namespace gibc::ast
{
  enum class BindingKind
  {
    Let,
    Var
  };

  struct DeclStmt final : Stmt
  {
    explicit DeclStmt(BindingKind kind, PatternPtr pattern, ExprPtr initializer, SourceRange range = {})
      : Stmt(range), kind(kind), pattern(std::move(pattern)), initializer(std::move(initializer))
    {
    }

    BindingKind kind;
    PatternPtr pattern;
    ExprPtr initializer;
    TypePtr annotation; // 可选，标注整个模式

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  enum class AssignOp
  {
    Assign,
    Add,
    Sub,
    Mul,
    Div,
    Mod
  };

  // 目标位置的可写性由语义分析检查。
  struct AssignStmt final : Stmt
  {
    explicit AssignStmt(ExprPtr target, AssignOp op, ExprPtr value, SourceRange range = {})
      : Stmt(range), target(std::move(target)), op(op), value(std::move(value))
    {
    }

    ExprPtr target;
    AssignOp op;
    ExprPtr value;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  // 包含作为语句的块、if 和 match，结果被丢弃。
  struct ExprStmt final : Stmt
  {
    explicit ExprStmt(ExprPtr expression, SourceRange range = {}) : Stmt(range), expression(std::move(expression))
    {
    }

    ExprPtr expression;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct WhileStmt final : Stmt
  {
    explicit WhileStmt(ExprPtr condition, Block body, SourceRange range = {})
      : Stmt(range), condition(std::move(condition)), body(std::move(body))
    {
    }

    ExprPtr condition;
    Block body;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct LoopStmt final : Stmt
  {
    explicit LoopStmt(Block body, SourceRange range = {}) : Stmt(range), body(std::move(body))
    {
    }

    Block body;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct ForInStmt final : Stmt
  {
    explicit ForInStmt(PatternPtr pattern, ExprPtr iterable, Block body, SourceRange range = {})
      : Stmt(range), pattern(std::move(pattern)), iterable(std::move(iterable)), body(std::move(body))
    {
    }

    PatternPtr pattern;
    ExprPtr iterable;
    Block body;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  // 裸 return 的 value 为空。
  struct ReturnStmt final : Stmt
  {
    explicit ReturnStmt(ExprPtr value, SourceRange range = {}) : Stmt(range), value(std::move(value))
    {
    }

    ExprPtr value;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct BreakStmt final : Stmt
  {
    using Stmt::Stmt;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };

  struct ContinueStmt final : Stmt
  {
    using Stmt::Stmt;

    void accept(Visitor &visitor) const override
    {
      visitor.visit(*this);
    }
  };
}
