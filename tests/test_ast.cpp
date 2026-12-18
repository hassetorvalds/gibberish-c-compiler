#include "ast/printer.hpp"

#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <variant>

using namespace gibc::ast;

void require(bool condition, const char *message)
{
  if (!condition)
    throw std::logic_error(message);
}

Program mainProgram(Block body)
{
  Program program{};
  program.items.push_back(Item{FnItem{Name{"main", {}}, {}, {}, {}, std::move(body), {}}});
  return program;
}

Decl let(std::string name, Expr initializer)
{
  return {BindingKind::Let, Pattern{Name{std::move(name), {}}}, {}, std::move(initializer), {}};
}

Program makeProgram()
{
  Block block{};

  // let x = 2 + 3 * 4;
  auto two = std::make_unique<Expr>(Expr{IntegerLiteral{2, {}}});
  auto three = std::make_unique<Expr>(Expr{IntegerLiteral{3, {}}});
  auto four = std::make_unique<Expr>(Expr{IntegerLiteral{4, {}}});
  BinaryExpr mul{std::move(three), std::move(four), {}, BinaryOp::Mul};
  require(!three && !four && mul.left && mul.right, "multiplication must own both operands");

  auto product = std::make_unique<Expr>(Expr{std::move(mul)});
  BinaryExpr add{std::move(two), std::move(product), {}, BinaryOp::Add};
  Decl x = let("x", Expr{std::move(add)});
  block.statements.push_back(Stmt{std::move(x)});

  // let y = (x - 2) * 2;
  auto reference = std::make_unique<Expr>(Expr{Variable{"x", {}}});
  auto subtrahend = std::make_unique<Expr>(Expr{IntegerLiteral{2, {}}});
  BinaryExpr sub{std::move(reference), std::move(subtrahend), {}, BinaryOp::Sub};

  auto difference = std::make_unique<Expr>(Expr{std::move(sub)});
  auto factor = std::make_unique<Expr>(Expr{IntegerLiteral{2, {}}});
  BinaryExpr scale{std::move(difference), std::move(factor), {}, BinaryOp::Mul};
  Decl y = let("y", Expr{std::move(scale)});
  block.statements.push_back(Stmt{std::move(y)});

  return mainProgram(std::move(block));
}

const BinaryExpr &expectBinary(const Expr &expr, BinaryOp op)
{
  const auto &binary = std::get<BinaryExpr>(expr.node);
  require(binary.op == op, "unexpected binary operator");
  require(binary.left && binary.right, "missing operand");
  return binary;
}

void checkProgram(const Program &program)
{
  require(program.items.size() == 1, "expected a single function");
  const auto &fn = std::get<FnItem>(program.items.front().node);
  require(fn.name.text == "main" && !fn.receiver && fn.params.empty() && !fn.returnType, "invalid main signature");
  const auto &statements = fn.body.statements;
  require(statements.size() == 2, "expected two statements");
  require(!fn.body.tail, "P0 main should have no tail expression");

  const auto &x = std::get<Decl>(statements[0].node);
  const auto &y = std::get<Decl>(statements[1].node);
  const auto &xName = std::get<Name>(x.pattern.node);
  const auto &yName = std::get<Name>(y.pattern.node);
  require(xName.text == "x" && yName.text == "y", "expected x followed by y");

  const auto &add = expectBinary(x.initializer, BinaryOp::Add);
  require(std::get<IntegerLiteral>(add.left->node).value == 2, "expected 2 on the left of +");
  const auto &mul = expectBinary(*add.right, BinaryOp::Mul);
  require(std::get<IntegerLiteral>(mul.left->node).value == 3, "expected 3 on the left of *");
  require(std::get<IntegerLiteral>(mul.right->node).value == 4, "expected 4 on the right of *");

  const auto &scale = expectBinary(y.initializer, BinaryOp::Mul);
  const auto &sub = expectBinary(*scale.left, BinaryOp::Sub);
  require(std::get<Variable>(sub.left->node).name == xName.text, "expected a reference to x");
  require(std::get<IntegerLiteral>(sub.right->node).value == 2, "expected subtraction by 2");
  require(std::get<IntegerLiteral>(scale.right->node).value == 2, "expected multiplication by 2");
}

void checkPrint(const Program &program, const std::string &expected)
{
  std::ostringstream out;
  print(program, out);
  if (out.str() != expected)
    throw std::logic_error("Expected AST:\n" + expected + "Actual AST:\n" + out.str());
}

// 与 P0 的解析范围无关，直接构造语法节点，检查有区别的写法不会合并。
void checkItems()
{
  Program program{};
  StructItem point{Name{"Point", {}}, {}, {}};
  auto element = std::make_unique<Type>(Type{SimpleType::I64, {}});
  point.fields.push_back(Field{Name{"xs", {}}, Type{ListType{std::move(element)}, {}}, {}});
  program.items.push_back(Item{std::move(point)});

  EnumItem message{Name{"Message", {}}, {}, {}};
  message.variants.push_back(EnumVariant{Name{"Stop", {}}, TupleType{}, {}});
  message.variants.push_back(EnumVariant{Name{"Reset", {}}, RecordType{}, {}});
  program.items.push_back(Item{std::move(message)});

  ImplItem impl{Name{"Point", {}}, {}, {}};
  FnItem method{Name{"reset", {}}, Receiver{true, {}}, {}, {}, {}, {}};
  method.params.push_back(Param{Name{"other", {}}, Type{NamedType{Name{"Point", {}}}, {}}, false, {}});
  method.body.statements.push_back(Stmt{AssignStmt{Expr{SelfExpr{}}, AssignOp::Assign, Expr{Variable{"other", {}}}, {}}});
  impl.functions.push_back(std::move(method));
  program.items.push_back(Item{std::move(impl)});

  checkPrint(program, R"(Program
  Struct Point
    Field xs
      ListType
        Type i64
  Enum Message
    Variant Stop
      TupleType
    Variant Reset
      RecordType
  Impl Point
    Fn reset
      Receiver var self
      Param other
        NamedType Point
      Block
        Assign =
          Self
          Variable other
)");
}

void checkPatterns()
{
  // match Value::Int(42,) { Value::Int(n,) if true => n }
  QualifiedPath path{Name{"Value", {}}, Name{"Int", {}}, {}};
  CallExpr call{std::make_unique<Expr>(Expr{path}), {}, true, {}};
  call.arguments.push_back(Expr{IntegerLiteral{42, {}}});
  MatchExpr match{std::make_unique<Expr>(Expr{std::move(call)}), {}, {}};
  TuplePattern payload{};
  payload.elements.push_back(Pattern{Name{"n", {}}});
  Pattern pattern{VariantPattern{path, std::move(payload), {}}};
  match.arms.push_back(MatchArm{std::move(pattern), Expr{BoolLiteral{true, {}}}, Expr{Variable{"n", {}}}, {}});

  Block block{};
  block.statements.push_back(Stmt{ExprStmt{Expr{std::move(match)}, {}}});
  block.tail = Expr{UnitLiteral{}};
  checkPrint(mainProgram(std::move(block)), R"(Program
  Fn main
    Block
      ExprStmt
        Match
          Call (trailing comma)
            Path Value::Int
            IntegerLiteral 42
          Arm
            VariantPattern
              Path Value::Int
              TuplePattern
                Binding n
            Guard
              BoolLiteral true
            Result
              Variable n
      Tail
        UnitLiteral
)");
}

void checkRecursion()
{
  // for _ in 0..=4:2 { if true { continue; } else { break; }; }
  auto number = [](std::uint64_t value)
  {
    return std::make_unique<Expr>(Expr{IntegerLiteral{value, {}}});
  };
  RangeExpr range{number(0), number(4), number(2), true, {}};
  IfExpr branch{};
  branch.branches.push_back(IfBranch{Expr{BoolLiteral{true, {}}}, {}, {}});
  branch.branches.front().body.statements.push_back(Stmt{ContinueStmt{}});
  branch.otherwise = std::make_unique<Block>();
  branch.otherwise->statements.push_back(Stmt{BreakStmt{}});

  ForInStmt loop{Pattern{Wildcard{}}, Expr{std::move(range)}, {}, {}};
  loop.body.statements.push_back(Stmt{ExprStmt{Expr{std::move(branch)}, {}}});
  Block block{};
  block.statements.push_back(Stmt{std::move(loop)});
  block.tail = Expr{std::make_unique<Block>()};
  checkPrint(mainProgram(std::move(block)), R"(Program
  Fn main
    Block
      ForIn
        Pattern
          Wildcard
        Iterable
          Range ..=
            IntegerLiteral 0
            IntegerLiteral 4
            Step
              IntegerLiteral 2
        Block
          ExprStmt
            If
              Branch
                BoolLiteral true
                Block
                  Continue
              Else
                Block
                  Break
      Tail
        Block
)");
}

int main()
{
  try
  {
    const Program program = makeProgram();
    checkProgram(program);
    checkPrint(program, R"(Program
  Fn main
    Block
      Decl let
        Binding x
        BinaryExpr +
          IntegerLiteral 2
          BinaryExpr *
            IntegerLiteral 3
            IntegerLiteral 4
      Decl let
        Binding y
        BinaryExpr *
          BinaryExpr -
            Variable x
            IntegerLiteral 2
          IntegerLiteral 2
)");

    checkPrint(Program{}, "Program\n");
    checkPrint(mainProgram({}), "Program\n  Fn main\n    Block\n");

    // 单独测试 AST 已能表示的尾表达式和除法，P0 解析器无需支持它们。
    Block withTail{};
    auto y = std::make_unique<Expr>(Expr{Variable{"y", {}}});
    auto two = std::make_unique<Expr>(Expr{IntegerLiteral{2, {}}});
    withTail.statements.push_back(Stmt{let("y", Expr{IntegerLiteral{8, {}}})});
    withTail.tail = Expr{BinaryExpr{std::move(y), std::move(two), {}, BinaryOp::Div}};
    checkPrint(mainProgram(std::move(withTail)), R"(Program
  Fn main
    Block
      Decl let
        Binding y
        IntegerLiteral 8
      Tail
        BinaryExpr /
          Variable y
          IntegerLiteral 2
)");
    checkItems();
    checkPatterns();
    checkRecursion();
    print(program, std::cout);
  }
  catch (const std::exception &error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
