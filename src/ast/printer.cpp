#include "ast/printer.hpp"

#include <limits>
#include <ostream>
#include <stdexcept>
#include <string_view>

namespace gibc::ast
{
  namespace
  {
    const char *symbol(BinaryOp op)
    {
      switch (op)
      {
      case BinaryOp::Add:
        return "+";
      case BinaryOp::Sub:
        return "-";
      case BinaryOp::Mul:
        return "*";
      case BinaryOp::Div:
        return "/";
      case BinaryOp::Mod:
        return "%";
      case BinaryOp::Lt:
        return "<";
      case BinaryOp::Le:
        return "<=";
      case BinaryOp::Gt:
        return ">";
      case BinaryOp::Ge:
        return ">=";
      case BinaryOp::Eq:
        return "==";
      case BinaryOp::Ne:
        return "!=";
      case BinaryOp::And:
        return "&&";
      case BinaryOp::Or:
        return "||";
      }
      throw std::logic_error("unknown binary operator");
    }

    const char *symbol(AssignOp op)
    {
      switch (op)
      {
      case AssignOp::Assign:
        return "=";
      case AssignOp::Add:
        return "+=";
      case AssignOp::Sub:
        return "-=";
      case AssignOp::Mul:
        return "*=";
      case AssignOp::Div:
        return "/=";
      case AssignOp::Mod:
        return "%=";
      }
      throw std::logic_error("unknown assignment operator");
    }

    // 每层复用同一个输出流。std::visit 要求每种节点都有对应的重载。
    struct Printer
    {
      std::ostream &out;
      std::size_t depth;

      Printer child() const
      {
        return {out, depth + 1};
      }

      std::ostream &line() const
      {
        return out << std::string(depth * 2, ' ');
      }

      template <class T>
      void children(const std::vector<T> &nodes) const
      {
        for (const auto &node : nodes)
          child()(node);
      }

      template <class T>
      void section(std::string_view label, const T &value) const
      {
        child().line() << label << '\n';
        child().child()(value);
      }

      template <class T>
      void operator()(const std::unique_ptr<T> &value) const
      {
        if (!value)
          throw std::logic_error("missing required AST child");
        (*this)(*value);
      }

      void operator()(const Item &item) const
      {
        std::visit(*this, item.node);
      }

      void operator()(const Stmt &stmt) const
      {
        std::visit(*this, stmt.node);
      }

      void operator()(const Expr &expr) const
      {
        std::visit(*this, expr.node);
      }

      void operator()(const StructItem &item) const
      {
        line() << "Struct " << item.name.text << '\n';
        children(item.fields);
      }

      void operator()(const EnumItem &item) const
      {
        line() << "Enum " << item.name.text << '\n';
        children(item.variants);
      }

      void operator()(const EnumVariant &variant) const
      {
        line() << "Variant " << variant.name.text << '\n';
        std::visit(child(), variant.payload);
      }

      void operator()(const ImplItem &item) const
      {
        line() << "Impl " << item.target.text << '\n';
        children(item.functions);
      }

      void operator()(const FnItem &fn) const
      {
        line() << "Fn " << fn.name.text << '\n';
        if (fn.receiver)
          child().line() << (fn.receiver->isMutable ? "Receiver var self" : "Receiver self") << '\n';
        children(fn.params);
        if (fn.returnType)
          section("ReturnType", *fn.returnType);
        child()(fn.body);
      }

      void operator()(const Param &param) const
      {
        line() << (param.isMutable ? "Param var " : "Param ") << param.name.text << '\n';
        child()(param.type);
      }

      void operator()(const Type &type) const
      {
        std::visit(*this, type.node);
      }

      void operator()(const NamedType &type) const
      {
        line() << "NamedType " << type.name.text << '\n';
      }

      void operator()(SimpleType type) const
      {
        switch (type)
        {
        case SimpleType::I32:
          line() << "Type i32\n";
          break;
        case SimpleType::U32:
          line() << "Type u32\n";
          break;
        case SimpleType::I64:
          line() << "Type i64\n";
          break;
        case SimpleType::F64:
          line() << "Type f64\n";
          break;
        case SimpleType::Bool:
          line() << "Type bool\n";
          break;
        case SimpleType::Char:
          line() << "Type char\n";
          break;
        case SimpleType::Str:
          line() << "Type str\n";
          break;
        case SimpleType::Unit:
          line() << "Type ()\n";
          break;
        }
      }

      void operator()(const ListType &type) const
      {
        line() << "ListType\n";
        child()(type.element);
      }

      void operator()(const DictType &type) const
      {
        line() << "DictType\n";
        child()(type.key);
        child()(type.value);
      }

      void operator()(const TupleType &type) const
      {
        line() << "TupleType\n";
        children(type.elements);
      }

      void operator()(const RecordType &type) const
      {
        line() << "RecordType\n";
        children(type.fields);
      }

      void operator()(const Field &field) const
      {
        line() << "Field " << field.name.text << '\n';
        child()(field.type);
      }

      void operator()(const Pattern &pattern) const
      {
        std::visit(*this, pattern.node);
      }

      void operator()(const Name &name) const
      {
        line() << "Binding " << name.text << '\n';
      }

      void operator()(const Wildcard &) const
      {
        line() << "Wildcard\n";
      }

      void operator()(const NegativePattern &pattern) const
      {
        line() << "NegativePattern\n";
        std::visit(child(), pattern.number);
      }

      void operator()(const TuplePattern &pattern) const
      {
        line() << "TuplePattern\n";
        children(pattern.elements);
      }

      void operator()(const RecordPattern &pattern) const
      {
        line() << "RecordPattern\n";
        children(pattern.fields);
      }

      void operator()(const FieldPattern &field) const
      {
        line() << "FieldPattern " << field.field.text << '\n';
        child()(field.binding);
      }

      void operator()(const StructPattern &pattern) const
      {
        line() << "StructPattern " << pattern.type.text << '\n';
        children(pattern.fields);
      }

      void operator()(const VariantPattern &pattern) const
      {
        line() << "VariantPattern\n";
        child()(pattern.path);
        std::visit(child(), pattern.payload);
      }

      void operator()(const Block &block) const
      {
        line() << "Block\n";
        children(block.statements);
        if (block.tail)
          section("Tail", *block.tail);
      }

      void operator()(const Decl &decl) const
      {
        line() << (decl.kind == BindingKind::Let ? "Decl let\n" : "Decl var\n");
        child()(decl.pattern);
        if (decl.annotation)
          child()(*decl.annotation);
        child()(decl.initializer);
      }

      void operator()(const AssignStmt &stmt) const
      {
        line() << "Assign " << symbol(stmt.op) << '\n';
        child()(stmt.target);
        child()(stmt.value);
      }

      void operator()(const ExprStmt &stmt) const
      {
        line() << "ExprStmt\n";
        child()(stmt.expression);
      }

      void operator()(const WhileStmt &stmt) const
      {
        line() << "While\n";
        child()(stmt.condition);
        child()(stmt.body);
      }

      void operator()(const LoopStmt &stmt) const
      {
        line() << "Loop\n";
        child()(stmt.body);
      }

      void operator()(const ForInStmt &stmt) const
      {
        line() << "ForIn\n";
        section("Pattern", stmt.pattern);
        section("Iterable", stmt.iterable);
        child()(stmt.body);
      }

      void operator()(const ReturnStmt &stmt) const
      {
        line() << "Return\n";
        if (stmt.value)
          child()(*stmt.value);
      }

      void operator()(const BreakStmt &) const
      {
        line() << "Break\n";
      }

      void operator()(const ContinueStmt &) const
      {
        line() << "Continue\n";
      }

      void operator()(const IntegerLiteral &literal) const
      {
        line() << "IntegerLiteral " << literal.value << '\n';
      }

      void operator()(const BoolLiteral &literal) const
      {
        line() << "BoolLiteral " << (literal.value ? "true" : "false") << '\n';
      }

      void operator()(const FloatLiteral &literal) const
      {
        const auto precision = out.precision(std::numeric_limits<double>::max_digits10);
        line() << "FloatLiteral " << literal.value << '\n';
        out.precision(precision);
      }

      void operator()(const CharLiteral &literal) const
      {
        const auto flags = out.flags();
        line() << "CharLiteral U+" << std::hex << std::uppercase << static_cast<std::uint32_t>(literal.value) << '\n';
        out.flags(flags);
      }

      void operator()(const StringLiteral &literal) const
      {
        line() << "StringLiteral \"";
        constexpr char hex[] = "0123456789ABCDEF";
        for (unsigned char c : literal.value)
        {
          if (c == '"' || c == '\\')
            out << '\\' << c;
          else if (c < 0x20 || c == 0x7f)
            out << "\\x" << hex[c >> 4] << hex[c & 15];
          else
            out << c;
        }
        out << "\"\n";
      }

      void operator()(const UnitLiteral &) const
      {
        line() << "UnitLiteral\n";
      }

      void operator()(const Variable &variable) const
      {
        line() << "Variable " << variable.name << '\n';
      }

      void operator()(const SelfExpr &) const
      {
        line() << "Self\n";
      }

      void operator()(const QualifiedPath &path) const
      {
        line() << "Path " << path.owner.text << "::" << path.member.text << '\n';
      }

      void operator()(const UnaryExpr &expr) const
      {
        line() << "UnaryExpr " << (expr.op == UnaryOp::Neg ? "-" : "!") << '\n';
        child()(expr.operand);
      }

      void operator()(const BinaryExpr &binary) const
      {
        line() << "BinaryExpr " << symbol(binary.op) << '\n';
        child()(binary.left);
        child()(binary.right);
      }

      void operator()(const RangeExpr &expr) const
      {
        line() << (expr.inclusive ? "Range ..=\n" : "Range ..\n");
        child()(expr.start);
        child()(expr.end);
        if (expr.step)
          section("Step", expr.step);
      }

      void operator()(const CastExpr &expr) const
      {
        line() << "Cast\n";
        child()(expr.operand);
        child()(expr.target);
      }

      void operator()(const CallExpr &expr) const
      {
        line() << (expr.trailingComma ? "Call (trailing comma)\n" : "Call\n");
        child()(expr.callee);
        children(expr.arguments);
      }

      void operator()(const MemberExpr &expr) const
      {
        line() << "Member " << expr.member.text << '\n';
        child()(expr.object);
      }

      void operator()(const TupleIndexExpr &expr) const
      {
        line() << "TupleIndex " << expr.index << '\n';
        child()(expr.object);
      }

      void operator()(const IndexExpr &expr) const
      {
        line() << "Index\n";
        child()(expr.object);
        child()(expr.index);
      }

      void operator()(const TupleExpr &expr) const
      {
        line() << "Tuple\n";
        children(expr.elements);
      }

      void operator()(const ListExpr &expr) const
      {
        line() << "List\n";
        children(expr.elements);
      }

      void operator()(const DictExpr &expr) const
      {
        line() << "Dict\n";
        children(expr.entries);
      }

      void operator()(const DictEntry &entry) const
      {
        line() << "Entry\n";
        child()(entry.key);
        child()(entry.value);
      }

      void operator()(const RecordExpr &expr) const
      {
        line() << "Record\n";
        children(expr.fields);
      }

      void operator()(const StructExpr &expr) const
      {
        line() << "StructExpr " << expr.type.text << '\n';
        children(expr.fields);
      }

      void operator()(const FieldInit &field) const
      {
        line() << "FieldInit " << field.field.text << '\n';
        child()(field.value);
      }

      void operator()(const RecordVariantExpr &expr) const
      {
        line() << "RecordVariant\n";
        child()(expr.path);
        child()(expr.payload);
      }

      void operator()(const IfExpr &expr) const
      {
        line() << "If\n";
        children(expr.branches);
        if (expr.otherwise)
          section("Else", expr.otherwise);
      }

      void operator()(const IfBranch &branch) const
      {
        line() << "Branch\n";
        child()(branch.condition);
        child()(branch.body);
      }

      void operator()(const MatchExpr &expr) const
      {
        line() << "Match\n";
        child()(expr.subject);
        children(expr.arms);
      }

      void operator()(const MatchArm &arm) const
      {
        line() << "Arm\n";
        child()(arm.pattern);
        if (arm.guard)
          section("Guard", *arm.guard);
        section("Result", arm.result);
      }
    };
  }

  void print(const Program &program, std::ostream &out)
  {
    out << "Program\n";
    Printer{out, 0}.children(program.items);
  }
}
