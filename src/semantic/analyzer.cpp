#include "semantic/analyzer.hpp"

#include "semantic/symbol_table.hpp"
#include "utils/diagnostic.hpp"

#include <cstdint>
#include <limits>
#include <string_view>

namespace gibc::semantic
{
  using namespace ast;

  namespace
  {
    [[noreturn]] void fail(SourceRange range, std::string_view message)
    {
      throw Diagnostic(Stage::Semantic, range.begin, message);
    }

    bool isBuiltin(const Type &type, SimpleType expected)
    {
      const auto *builtin = dynamic_cast<const BuiltinType *>(&type);
      return builtin && builtin->kind == expected;
    }

    FnItem &entryPoint(Program &program)
    {
      if (program.items.empty())
        fail(program.range, "missing entry function 'main'");

      auto *fn = dynamic_cast<FnItem *>(program.items.front().get());
      if (!fn)
        fail(program.items.front()->range, "only the entry function is supported");
      if (fn->name.text != "main")
        fail(fn->name.range, "expected entry function 'main'");
      if (program.items.size() > 1)
        fail(program.items[1]->range, "only one top-level function 'main' is supported");
      if (fn->receiver)
        fail(fn->receiver->range, "'main' cannot have a receiver");
      if (!fn->params.empty())
        fail(fn->params.front().range, "'main' cannot have parameters");
      if (fn->returnType && !isBuiltin(*fn->returnType, SimpleType::Unit))
        fail(fn->returnType->range, "'main' must return ()");
      return *fn;
    }

    SimpleType resolveVariable(VariableExpr &variable, const SymbolTable &symbols)
    {
      const auto *symbol = symbols.lookup(variable.name);
      if (!symbol)
        fail(variable.range, "undeclared name '" + variable.name + "'");
      if (symbol->kind != SymbolKind::Local)
        fail(variable.range, "'" + variable.name + "' is not a local variable");
      variable.symbol = symbol->id;
      return symbol->type;
    }

    SimpleType checkExpression(Expr &expr, const SymbolTable &symbols);

    SimpleType checkBinary(BinaryExpr &binary, const SymbolTable &symbols)
    {
      switch (binary.op)
      {
      case BinaryOp::Add:
      case BinaryOp::Sub:
      case BinaryOp::Mul:
        if (checkExpression(*binary.left, symbols) != SimpleType::I32)
          fail(binary.left->range, "expected i32 operand");
        if (checkExpression(*binary.right, symbols) != SimpleType::I32)
          fail(binary.right->range, "expected i32 operand");
        return SimpleType::I32;
      default:
        fail(binary.range, "only binary '+', '-' and '*' are supported");
      }
    }

    SimpleType inferType(Expr &expr, const SymbolTable &symbols)
    {
      if (const auto *integer = dynamic_cast<const IntegerLiteral *>(&expr))
      {
        if (integer->value > std::numeric_limits<std::int32_t>::max())
          fail(integer->range, "integer literal out of range for i32");
        return SimpleType::I32;
      }
      if (auto *variable = dynamic_cast<VariableExpr *>(&expr))
        return resolveVariable(*variable, symbols);
      if (auto *binary = dynamic_cast<BinaryExpr *>(&expr))
        return checkBinary(*binary, symbols);
      if (dynamic_cast<const BoolLiteral *>(&expr))
        return SimpleType::Bool;
      if (dynamic_cast<const UnitLiteral *>(&expr))
        return SimpleType::Unit;
      fail(expr.range, "unsupported expression");
    }

    SimpleType checkExpression(Expr &expr, const SymbolTable &symbols)
    {
      expr.inferredType = inferType(expr, symbols);
      return *expr.inferredType;
    }

    void checkDeclaration(DeclStmt &decl, SymbolTable &symbols)
    {
      if (decl.kind != BindingKind::Let)
        fail(decl.range, "only 'let' declarations are supported");
      auto *binding = dynamic_cast<BindingPattern *>(decl.pattern.get());
      if (!binding)
        fail(decl.pattern->range, "expected a single binding name");
      if (decl.annotation && !isBuiltin(*decl.annotation, SimpleType::I32))
        fail(decl.annotation->range, "only i32 bindings are supported");

      // 初始化式只能引用声明前可见的名字。
      const auto type = checkExpression(*decl.initializer, symbols);
      if (type != SimpleType::I32)
        fail(decl.initializer->range, "expected i32 initializer");
      symbols.declare(binding->name, SymbolKind::Local, type);
    }

    SimpleType checkBlock(Block &block, SymbolTable &symbols)
    {
      symbols.enterScope();
      for (auto &statement : block.statements)
      {
        auto *decl = dynamic_cast<DeclStmt *>(statement.get());
        if (!decl)
          fail(statement->range, "only 'let' declarations are supported");
        checkDeclaration(*decl, symbols);
      }
      const auto type = block.tail ? checkExpression(*block.tail, symbols) : SimpleType::Unit;
      symbols.leaveScope();
      return type;
    }
  }

  void analyze(Program &program)
  {
    SymbolTable symbols;
    auto &main = entryPoint(program);
    symbols.declare(main.name, SymbolKind::Function, SimpleType::Unit);
    if (checkBlock(main.body, symbols) != SimpleType::Unit)
      fail(main.body.tail->range, "'main' must return ()");
  }
}
