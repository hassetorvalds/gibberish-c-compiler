#pragma once

#include "ast/pattern.hpp"

namespace gibc::ast
{
  struct Expr;
  struct Block;
  struct Stmt;
  struct FieldInit;
  struct DictEntry;
  struct IfBranch;
  struct MatchArm;

  // 直接递归的子表达式用独占指针。除显式标为可选的成员外，指针必须非空。
  using ExprPtr = std::unique_ptr<Expr>;

  struct Variable
  {
    std::string name;
    SourceRange range;
    std::optional<SymbolId> symbol = std::nullopt;
  };

  struct SelfExpr
  {
    SourceRange range;
    std::optional<SymbolId> symbol = std::nullopt;
  };

  enum class UnaryOp
  {
    Neg,
    Not
  };

  enum class BinaryOp
  {
    Add,
    Sub,
    Mul,
    Div,
    Mod,
    Lt,
    Le,
    Gt,
    Ge,
    Eq,
    Ne,
    And,
    Or
  };

  struct UnaryExpr
  {
    UnaryOp op;
    ExprPtr operand;
    SourceRange range;
  };

  struct BinaryExpr
  {
    ExprPtr left;
    ExprPtr right;
    SourceRange range;
    BinaryOp op;
  };

  struct RangeExpr
  {
    ExprPtr start;
    ExprPtr end;
    ExprPtr step; // 可选，省略时步长为 1
    bool inclusive;
    SourceRange range;
  };

  struct CastExpr
  {
    ExprPtr operand;
    Type target;
    SourceRange range;
  };

  struct CallExpr
  {
    ExprPtr callee;
    std::vector<Expr> arguments;
    // 名称解析后才能判断是否为要求尾随逗号的单字段位置变体。
    bool trailingComma;
    SourceRange range;
  };

  struct MemberExpr
  {
    ExprPtr object;
    Name member;
    SourceRange range;
  };

  struct TupleIndexExpr
  {
    ExprPtr object;
    std::size_t index;
    SourceRange range;
  };

  struct IndexExpr
  {
    ExprPtr object;
    ExprPtr index;
    SourceRange range;
  };

  struct TupleExpr
  {
    std::vector<Expr> elements;
    SourceRange range;
  };

  struct ListExpr
  {
    std::vector<Expr> elements;
    SourceRange range;
  };

  struct DictExpr
  {
    std::vector<DictEntry> entries;
    SourceRange range;
  };

  struct RecordExpr
  {
    std::vector<FieldInit> fields;
    SourceRange range;
  };

  struct StructExpr
  {
    Name type;
    std::vector<FieldInit> fields;
    SourceRange range;
  };

  struct RecordVariantExpr
  {
    QualifiedPath path;
    RecordExpr payload;
    SourceRange range;
  };

  struct IfExpr
  {
    std::vector<IfBranch> branches; // 首项为 if，其后为 elif
    std::unique_ptr<Block> otherwise; // 可选的 else
    SourceRange range;
  };

  struct MatchExpr
  {
    ExprPtr subject;
    std::vector<MatchArm> arms;
    SourceRange range;
  };

  struct Expr
  {
    std::variant<IntegerLiteral, FloatLiteral, BoolLiteral, CharLiteral, StringLiteral, UnitLiteral,
                 Variable, QualifiedPath, SelfExpr, UnaryExpr, BinaryExpr, RangeExpr, CastExpr, CallExpr,
                 MemberExpr, TupleIndexExpr, IndexExpr, TupleExpr, ListExpr, DictExpr, RecordExpr,
                 StructExpr, RecordVariantExpr, std::unique_ptr<Block>, IfExpr, MatchExpr> node;
  };

  struct FieldInit
  {
    Name field;
    Expr value; // 简写 x 展开为 x: x
    SourceRange range;
  };

  struct DictEntry
  {
    Expr key;
    Expr value;
    SourceRange range;
  };

  struct MatchArm
  {
    Pattern pattern;
    std::optional<Expr> guard;
    Expr result;
    SourceRange range;
  };

  struct Block
  {
    std::vector<Stmt> statements;
    std::optional<Expr> tail;
    SourceRange range;
  };

  struct IfBranch
  {
    Expr condition;
    Block body;
    SourceRange range;
  };

  enum class BindingKind
  {
    Let,
    Var
  };

  struct Decl
  {
    BindingKind kind;
    Pattern pattern;
    std::optional<Type> annotation;
    Expr initializer;
    SourceRange range;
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

  struct AssignStmt
  {
    Expr target; // 由语义检查判断最终位置是否可写
    AssignOp op;
    Expr value;
    SourceRange range;
  };

  struct ExprStmt
  {
    Expr expression; // 包含独立使用的块、if、match，结果被丢弃
    SourceRange range;
  };

  struct WhileStmt
  {
    Expr condition;
    Block body;
    SourceRange range;
  };

  struct LoopStmt
  {
    Block body;
    SourceRange range;
  };

  struct ForInStmt
  {
    Pattern pattern;
    Expr iterable;
    Block body;
    SourceRange range;
  };

  struct ReturnStmt
  {
    std::optional<Expr> value;
    SourceRange range;
  };

  struct BreakStmt
  {
    SourceRange range;
  };

  struct ContinueStmt
  {
    SourceRange range;
  };

  struct Stmt
  {
    std::variant<Decl, AssignStmt, ExprStmt, WhileStmt, LoopStmt, ForInStmt, ReturnStmt, BreakStmt, ContinueStmt> node;
  };

  // 顶层项和 impl 内部的函数
  struct Param
  {
    Name name;
    Type type;
    bool isMutable;
    SourceRange range;
  };

  struct Receiver
  {
    bool isMutable;
    SourceRange range;
    std::optional<SymbolId> symbol = std::nullopt;
  };

  struct FnItem
  {
    Name name;
    std::optional<Receiver> receiver; // 仅 impl 方法允许 self 或 var self
    std::vector<Param> params;
    std::optional<Type> returnType;
    Block body;
    SourceRange range;
  };

  struct StructItem
  {
    Name name;
    std::vector<Field> fields;
    SourceRange range;
  };

  struct EnumVariant
  {
    Name name;
    std::variant<TupleType, RecordType> payload;
    SourceRange range;
  };

  struct EnumItem
  {
    Name name;
    std::vector<EnumVariant> variants;
    SourceRange range;
  };

  struct ImplItem
  {
    Name target;
    std::vector<FnItem> functions;
    SourceRange range;
  };

  struct Item
  {
    std::variant<StructItem, EnumItem, ImplItem, FnItem> node;
  };

  struct Program
  {
    std::vector<Item> items;
    SourceRange range;
  };
}
