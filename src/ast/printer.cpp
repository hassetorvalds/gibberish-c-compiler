#include "ast/printer.hpp"

#include <limits>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace gibc::ast
{
  namespace
  {
    const char *spelling(BinaryOp op)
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

    const char *spelling(AssignOp op)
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

    const char *spelling(SimpleType type)
    {
      switch (type)
      {
      case SimpleType::I32:
        return "i32";
      case SimpleType::U32:
        return "u32";
      case SimpleType::I64:
        return "i64";
      case SimpleType::F64:
        return "f64";
      case SimpleType::Bool:
        return "bool";
      case SimpleType::Char:
        return "char";
      case SimpleType::Str:
        return "str";
      case SimpleType::Unit:
        return "()";
      }
      throw std::logic_error("unknown simple type");
    }

    struct Printer final : Visitor
    {
      Printer(std::ostream &out, std::size_t depth) : out(out), depth(depth)
      {
      }

      std::ostream &out;
      std::size_t depth;

      Printer nested() const
      {
        return {out, depth + 1};
      }

      std::ostream &line() const
      {
        return out << std::string(depth * 2, ' ');
      }

      template <class T> void child(const T &node) const
      {
        auto printer = nested();
        printer.visit(node);
      }

      template <class T> void children(const std::vector<T> &nodes) const
      {
        for (const auto &node : nodes)
          child(node);
      }

      template <class T> void section(std::string_view label, const T &value) const
      {
        auto sectionPrinter = nested();
        sectionPrinter.line() << label << '\n';
        sectionPrinter.child(value);
      }

      template <class T> void visit(const std::unique_ptr<T> &value)
      {
        if (!value)
          throw std::logic_error("missing required AST child");
        value->accept(*this);
      }

      // 顶层项与函数
      void visit(const StructItem &item) override
      {
        line() << "Struct " << item.name.text << '\n';
        children(item.fields);
      }

      void visit(const EnumItem &item) override
      {
        line() << "Enum " << item.name.text << '\n';
        children(item.variants);
      }

      void visit(const EnumVariant &variant) const
      {
        line() << "Variant " << variant.name.text << '\n';
        child(variant.payload);
      }

      void visit(const ImplItem &item) override
      {
        line() << "Impl " << item.target.text << '\n';
        children(item.functions);
      }

      void visit(const FnItem &fn) override
      {
        line() << "Fn " << fn.name.text << '\n';
        if (fn.receiver)
          nested().line() << (fn.receiver->isMutable ? "Receiver var self" : "Receiver self") << '\n';
        children(fn.params);
        if (fn.returnType)
          section("ReturnType", fn.returnType);
        child(fn.body);
      }

      void visit(const Param &param) const
      {
        line() << (param.isMutable ? "Param var " : "Param ") << param.name.text << '\n';
        child(param.type);
      }

      // 类型标注
      void visit(const NamedType &type) override
      {
        line() << "NamedType " << type.name.text << '\n';
      }

      void visit(const BuiltinType &type) override
      {
        line() << "Type " << spelling(type.kind) << '\n';
      }

      void visit(const ListType &type) override
      {
        line() << "ListType\n";
        child(type.element);
      }

      void visit(const DictType &type) override
      {
        line() << "DictType\n";
        child(type.key);
        child(type.value);
      }

      void visit(const TupleType &type) override
      {
        line() << "TupleType\n";
        children(type.elements);
      }

      void visit(const RecordType &type) override
      {
        line() << "RecordType\n";
        children(type.fields);
      }

      void visit(const Field &field) const
      {
        line() << "Field " << field.name.text << '\n';
        child(field.type);
      }

      // 绑定与解构模式
      void visit(const BindingPattern &pattern) override
      {
        line() << "Binding " << pattern.name.text << '\n';
      }

      void visit(const WildcardPattern &) override
      {
        line() << "Wildcard\n";
      }

      void visit(const LiteralPattern &pattern) override
      {
        visit(pattern.literal);
      }

      void visit(const NegativePattern &pattern) override
      {
        line() << "NegativePattern\n";
        child(pattern.number);
      }

      void visit(const TuplePattern &pattern) override
      {
        line() << "TuplePattern\n";
        children(pattern.elements);
      }

      void visit(const RecordPattern &pattern) override
      {
        line() << "RecordPattern\n";
        children(pattern.fields);
      }

      void visit(const FieldPattern &field) const
      {
        line() << "FieldPattern " << field.field.text << '\n';
        child(field.binding);
      }

      void visit(const StructPattern &pattern) override
      {
        line() << "StructPattern " << pattern.type.text << '\n';
        children(pattern.fields);
      }

      void visit(const VariantPattern &pattern) override
      {
        line() << "VariantPattern\n";
        child(pattern.path);
        child(pattern.payload);
      }

      // 块与语句
      void visit(const BlockExpr &expr) override
      {
        visit(expr.body);
      }

      void visit(const Block &block) const
      {
        line() << "Block\n";
        children(block.statements);
        if (block.tail)
          section("Tail", block.tail);
      }

      void visit(const DeclStmt &decl) override
      {
        line() << (decl.kind == BindingKind::Let ? "Decl let\n" : "Decl var\n");
        child(decl.pattern);
        if (decl.annotation)
          child(decl.annotation);
        child(decl.initializer);
      }

      void visit(const AssignStmt &stmt) override
      {
        line() << "Assign " << spelling(stmt.op) << '\n';
        child(stmt.target);
        child(stmt.value);
      }

      void visit(const ExprStmt &stmt) override
      {
        line() << "ExprStmt\n";
        child(stmt.expression);
      }

      void visit(const WhileStmt &stmt) override
      {
        line() << "While\n";
        child(stmt.condition);
        child(stmt.body);
      }

      void visit(const LoopStmt &stmt) override
      {
        line() << "Loop\n";
        child(stmt.body);
      }

      void visit(const ForInStmt &stmt) override
      {
        line() << "ForIn\n";
        section("Pattern", stmt.pattern);
        section("Iterable", stmt.iterable);
        child(stmt.body);
      }

      void visit(const ReturnStmt &stmt) override
      {
        line() << "Return\n";
        if (stmt.value)
          child(stmt.value);
      }

      void visit(const BreakStmt &) override
      {
        line() << "Break\n";
      }

      void visit(const ContinueStmt &) override
      {
        line() << "Continue\n";
      }

      // 字面量与名称
      void visit(const IntegerLiteral &literal) override
      {
        line() << "IntegerLiteral " << literal.value << '\n';
      }

      void visit(const BoolLiteral &literal) override
      {
        line() << "BoolLiteral " << (literal.value ? "true" : "false") << '\n';
      }

      void visit(const FloatLiteral &literal) override
      {
        const auto precision = out.precision(std::numeric_limits<double>::max_digits10);
        line() << "FloatLiteral " << literal.value << '\n';
        out.precision(precision);
      }

      void visit(const CharLiteral &literal) override
      {
        const auto flags = out.flags();
        line() << "CharLiteral U+" << std::hex << std::uppercase << static_cast<std::uint32_t>(literal.value) << '\n';
        out.flags(flags);
      }

      void visit(const StringLiteral &literal) override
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

      void visit(const UnitLiteral &) override
      {
        line() << "UnitLiteral\n";
      }

      void visit(const VariableExpr &variable) override
      {
        line() << "Variable " << variable.name << '\n';
      }

      void visit(const SelfExpr &) override
      {
        line() << "Self\n";
      }

      void visit(const PathExpr &expr) override
      {
        visit(expr.path);
      }

      void visit(const QualifiedPath &path) const
      {
        line() << "Path " << path.owner.text << "::" << path.member.text << '\n';
      }

      // 运算、调用与访问
      void visit(const UnaryExpr &expr) override
      {
        line() << "UnaryExpr " << (expr.op == UnaryOp::Neg ? "-" : "!") << '\n';
        child(expr.operand);
      }

      void visit(const BinaryExpr &binary) override
      {
        line() << "BinaryExpr " << spelling(binary.op) << '\n';
        child(binary.left);
        child(binary.right);
      }

      void visit(const RangeExpr &expr) override
      {
        line() << (expr.inclusive ? "Range ..=\n" : "Range ..\n");
        child(expr.start);
        child(expr.end);
        if (expr.step)
          section("Step", expr.step);
      }

      void visit(const CastExpr &expr) override
      {
        line() << "Cast\n";
        child(expr.operand);
        child(expr.target);
      }

      void visit(const CallExpr &expr) override
      {
        line() << (expr.trailingComma ? "Call (trailing comma)\n" : "Call\n");
        child(expr.callee);
        children(expr.arguments);
      }

      void visit(const MemberExpr &expr) override
      {
        line() << "Member " << expr.member.text << '\n';
        child(expr.object);
      }

      void visit(const TupleIndexExpr &expr) override
      {
        line() << "TupleIndex " << expr.index << '\n';
        child(expr.object);
      }

      void visit(const IndexExpr &expr) override
      {
        line() << "Index\n";
        child(expr.object);
        child(expr.index);
      }

      // 容器与复合值
      void visit(const TupleExpr &expr) override
      {
        line() << "Tuple\n";
        children(expr.elements);
      }

      void visit(const ListExpr &expr) override
      {
        line() << "List\n";
        children(expr.elements);
      }

      void visit(const DictExpr &expr) override
      {
        line() << "Dict\n";
        children(expr.entries);
      }

      void visit(const DictEntry &entry) const
      {
        line() << "Entry\n";
        child(entry.key);
        child(entry.value);
      }

      void visit(const RecordExpr &expr) override
      {
        line() << "Record\n";
        children(expr.fields);
      }

      void visit(const StructExpr &expr) override
      {
        line() << "StructExpr " << expr.type.text << '\n';
        children(expr.fields);
      }

      void visit(const FieldInit &field) const
      {
        line() << "FieldInit " << field.field.text << '\n';
        child(field.value);
      }

      void visit(const RecordVariantExpr &expr) override
      {
        line() << "RecordVariant\n";
        child(expr.path);
        child(expr.payload);
      }

      // 条件与匹配
      void visit(const IfExpr &expr) override
      {
        line() << "If\n";
        children(expr.branches);
        if (expr.otherwise)
          section("Else", *expr.otherwise);
      }

      void visit(const IfBranch &branch) const
      {
        line() << "Branch\n";
        child(branch.condition);
        child(branch.body);
      }

      void visit(const MatchExpr &expr) override
      {
        line() << "Match\n";
        child(expr.subject);
        children(expr.arms);
      }

      void visit(const MatchArm &arm) const
      {
        line() << "Arm\n";
        child(arm.pattern);
        if (arm.guard)
          section("Guard", arm.guard);
        section("Result", arm.result);
      }
    };
  }

  void print(const Program &program, std::ostream &out)
  {
    out << "Program\n";
    Printer printer{out, 0};
    printer.children(program.items);
  }
}
