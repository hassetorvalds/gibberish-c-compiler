#pragma once

namespace gibc::ast
{
  // 只读访问者。每种具体节点都有独立入口，新增节点时编译器会检查遗漏的重载。
  struct Visitor
  {
    virtual ~Visitor() = default;

    // 类型标注
    virtual void visit(const struct BuiltinType &) = 0;
    virtual void visit(const struct NamedType &) = 0;
    virtual void visit(const struct ListType &) = 0;
    virtual void visit(const struct DictType &) = 0;
    virtual void visit(const struct TupleType &) = 0;
    virtual void visit(const struct RecordType &) = 0;

    // 字面量
    virtual void visit(const struct IntegerLiteral &) = 0;
    virtual void visit(const struct FloatLiteral &) = 0;
    virtual void visit(const struct BoolLiteral &) = 0;
    virtual void visit(const struct CharLiteral &) = 0;
    virtual void visit(const struct StringLiteral &) = 0;
    virtual void visit(const struct UnitLiteral &) = 0;

    // 模式
    virtual void visit(const struct BindingPattern &) = 0;
    virtual void visit(const struct WildcardPattern &) = 0;
    virtual void visit(const struct LiteralPattern &) = 0;
    virtual void visit(const struct NegativePattern &) = 0;
    virtual void visit(const struct TuplePattern &) = 0;
    virtual void visit(const struct RecordPattern &) = 0;
    virtual void visit(const struct StructPattern &) = 0;
    virtual void visit(const struct VariantPattern &) = 0;

    // 表达式
    virtual void visit(const struct VariableExpr &) = 0;
    virtual void visit(const struct PathExpr &) = 0;
    virtual void visit(const struct SelfExpr &) = 0;
    virtual void visit(const struct UnaryExpr &) = 0;
    virtual void visit(const struct BinaryExpr &) = 0;
    virtual void visit(const struct RangeExpr &) = 0;
    virtual void visit(const struct CastExpr &) = 0;
    virtual void visit(const struct CallExpr &) = 0;
    virtual void visit(const struct MemberExpr &) = 0;
    virtual void visit(const struct TupleIndexExpr &) = 0;
    virtual void visit(const struct IndexExpr &) = 0;
    virtual void visit(const struct TupleExpr &) = 0;
    virtual void visit(const struct ListExpr &) = 0;
    virtual void visit(const struct DictExpr &) = 0;
    virtual void visit(const struct RecordExpr &) = 0;
    virtual void visit(const struct StructExpr &) = 0;
    virtual void visit(const struct RecordVariantExpr &) = 0;
    virtual void visit(const struct BlockExpr &) = 0;
    virtual void visit(const struct IfExpr &) = 0;
    virtual void visit(const struct MatchExpr &) = 0;

    // 语句
    virtual void visit(const struct DeclStmt &) = 0;
    virtual void visit(const struct AssignStmt &) = 0;
    virtual void visit(const struct ExprStmt &) = 0;
    virtual void visit(const struct WhileStmt &) = 0;
    virtual void visit(const struct LoopStmt &) = 0;
    virtual void visit(const struct ForInStmt &) = 0;
    virtual void visit(const struct ReturnStmt &) = 0;
    virtual void visit(const struct BreakStmt &) = 0;
    virtual void visit(const struct ContinueStmt &) = 0;

    // 顶层项
    virtual void visit(const struct FnItem &) = 0;
    virtual void visit(const struct StructItem &) = 0;
    virtual void visit(const struct EnumItem &) = 0;
    virtual void visit(const struct ImplItem &) = 0;
  };
}
