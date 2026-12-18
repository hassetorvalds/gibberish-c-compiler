#include "ast/printer.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"

#include <cstdint>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace
{
  using namespace gibc::ast;

  void require(bool condition, const char *message)
  {
    if (!condition)
      throw std::logic_error(message);
  }

  static_assert(std::has_virtual_destructor_v<Node>);
  static_assert(std::is_abstract_v<Expr> && std::is_abstract_v<Stmt> && std::is_abstract_v<Item>);
  static_assert(std::is_abstract_v<Pattern> && std::is_abstract_v<Type>);

  static_assert(std::is_base_of_v<Expr, BinaryExpr>);
  static_assert(std::is_base_of_v<Stmt, DeclStmt>);
  static_assert(std::is_base_of_v<Item, FnItem>);
  static_assert(std::is_base_of_v<Pattern, NegativePattern>);
  static_assert(std::is_base_of_v<Type, TupleType>);
  static_assert(std::is_constructible_v<NegativePattern, std::unique_ptr<FloatLiteral>>);
  static_assert(!std::is_constructible_v<NegativePattern, std::unique_ptr<BoolLiteral>>);
  static_assert(!std::is_constructible_v<LiteralPattern, std::unique_ptr<UnitLiteral>>);

  Program mainProgram(Block body)
  {
    Program program{};
    auto fn = std::make_unique<FnItem>(Name{"main", {}});
    fn->body = std::move(body);
    program.items.push_back(std::move(fn));
    return program;
  }

  StmtPtr let(std::string name, ExprPtr initializer)
  {
    auto binding = std::make_unique<BindingPattern>(Name{std::move(name), {}});
    return std::make_unique<DeclStmt>(BindingKind::Let, std::move(binding), std::move(initializer));
  }

  ExprPtr integer(std::uint64_t value)
  {
    return std::make_unique<IntegerLiteral>(value);
  }

  ExprPtr variable(std::string name)
  {
    return std::make_unique<VariableExpr>(std::move(name));
  }

  ExprPtr binary(ExprPtr left, BinaryOp op, ExprPtr right)
  {
    auto expr = std::make_unique<BinaryExpr>(std::move(left), op, std::move(right));
    require(!left && !right && expr->left && expr->right, "binary expression must own both operands");
    return expr;
  }

  Program makeProgram()
  {
    Block block{};

    // let x = 2 + 3 * 4;
    auto product = binary(integer(3), BinaryOp::Mul, integer(4));
    auto x = binary(integer(2), BinaryOp::Add, std::move(product));
    block.statements.push_back(let("x", std::move(x)));

    // let y = (x - 2) * 2;
    auto difference = binary(variable("x"), BinaryOp::Sub, integer(2));
    auto y = binary(std::move(difference), BinaryOp::Mul, integer(2));
    block.statements.push_back(let("y", std::move(y)));

    return mainProgram(std::move(block));
  }

  template <class Expected, class Base> const Expected &expectNode(const std::unique_ptr<Base> &node)
  {
    const auto *value = dynamic_cast<const Expected *>(node.get());
    require(value != nullptr, "missing node or unexpected runtime type");
    return *value;
  }

  const BinaryExpr &expectBinary(const ExprPtr &expr, BinaryOp op)
  {
    const auto &binary = expectNode<BinaryExpr>(expr);
    require(binary.op == op, "unexpected binary operator");
    require(binary.left && binary.right, "missing operand");
    return binary;
  }

  void checkProgram(const Program &program)
  {
    require(program.items.size() == 1, "expected a single function");
    const auto &fn = expectNode<FnItem>(program.items.front());
    require(fn.name.text == "main" && !fn.receiver && fn.params.empty() && !fn.returnType, "invalid main signature");
    const auto &statements = fn.body.statements;
    require(statements.size() == 2, "expected two statements");
    require(!fn.body.tail, "P0 main should have no tail expression");

    const auto &x = expectNode<DeclStmt>(statements[0]);
    const auto &y = expectNode<DeclStmt>(statements[1]);
    const auto &xBinding = expectNode<BindingPattern>(x.pattern);
    const auto &yBinding = expectNode<BindingPattern>(y.pattern);
    require(xBinding.name.text == "x" && yBinding.name.text == "y", "expected x followed by y");

    const auto &add = expectBinary(x.initializer, BinaryOp::Add);
    require(expectNode<IntegerLiteral>(add.left).value == 2, "expected 2 on the left of +");
    const auto &mul = expectBinary(add.right, BinaryOp::Mul);
    require(expectNode<IntegerLiteral>(mul.left).value == 3, "expected 3 on the left of *");
    require(expectNode<IntegerLiteral>(mul.right).value == 4, "expected 4 on the right of *");

    const auto &scale = expectBinary(y.initializer, BinaryOp::Mul);
    const auto &sub = expectBinary(scale.left, BinaryOp::Sub);
    require(expectNode<VariableExpr>(sub.left).name == xBinding.name.text, "expected a reference to x");
    require(expectNode<IntegerLiteral>(sub.right).value == 2, "expected subtraction by 2");
    require(expectNode<IntegerLiteral>(scale.right).value == 2, "expected multiplication by 2");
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
    auto point = std::make_unique<StructItem>(Name{"Point", {}});
    auto list = std::make_unique<ListType>(std::make_unique<BuiltinType>(SimpleType::I64));
    point->fields.push_back(Field{Name{"xs", {}}, std::move(list), {}});
    program.items.push_back(std::move(point));

    auto message = std::make_unique<EnumItem>(Name{"Message", {}});
    message->variants.push_back(EnumVariant{Name{"Stop", {}}, std::make_unique<TupleType>(), {}});
    message->variants.push_back(EnumVariant{Name{"Reset", {}}, std::make_unique<RecordType>(), {}});
    program.items.push_back(std::move(message));

    auto impl = std::make_unique<ImplItem>(Name{"Point", {}});
    FnItem method{Name{"reset", {}}};
    method.receiver = Receiver{true, {}};
    auto type = std::make_unique<NamedType>(Name{"Point", {}});
    method.params.push_back(Param{Name{"other", {}}, std::move(type), false, {}});
    method.body.statements.push_back(
      std::make_unique<AssignStmt>(std::make_unique<SelfExpr>(), AssignOp::Assign, variable("other")));
    impl->functions.push_back(std::move(method));
    program.items.push_back(std::move(impl));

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
    auto call = std::make_unique<CallExpr>(std::make_unique<PathExpr>(path));
    call->trailingComma = true;
    call->arguments.push_back(integer(42));
    auto match = std::make_unique<MatchExpr>(std::move(call));
    auto payload = std::make_unique<TuplePattern>();
    payload->elements.push_back(std::make_unique<BindingPattern>(Name{"n", {}}));
    auto pattern = std::make_unique<VariantPattern>(path, std::move(payload));
    match->arms.push_back(MatchArm{std::move(pattern), std::make_unique<BoolLiteral>(true), variable("n"), {}});

    Block block{};
    block.statements.push_back(std::make_unique<ExprStmt>(std::move(match)));
    block.tail = std::make_unique<UnitLiteral>();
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

  void checkLiteralPatterns()
  {
    // -1 的模式包含负号，字面量本身只对应数字。
    const gibc::SourceRange range{{0, 1, 1}, {2, 1, 3}};
    const gibc::SourceRange digits{{1, 1, 2}, range.end};
    PatternPtr negative = std::make_unique<NegativePattern>(std::make_unique<IntegerLiteral>(1, digits), range);
    require(negative->range.begin.offset == 0 && negative->range.end.offset == 2, "incorrect negative pattern range");
    const auto &number = expectNode<NegativePattern>(negative).number;
    require(number && number->range.begin.offset == 1, "literal range should exclude the minus sign");

    auto match = std::make_unique<MatchExpr>(variable("x"));
    match->arms.push_back(MatchArm{std::move(negative), nullptr, integer(0), {}});
    auto positive = std::make_unique<LiteralPattern>(std::make_unique<IntegerLiteral>(2));
    match->arms.push_back(MatchArm{std::move(positive), nullptr, integer(1), {}});

    Block block{};
    block.statements.push_back(std::make_unique<ExprStmt>(std::move(match)));
    checkPrint(mainProgram(std::move(block)), R"(Program
  Fn main
    Block
      ExprStmt
        Match
          Variable x
          Arm
            NegativePattern
              IntegerLiteral 1
            Result
              IntegerLiteral 0
          Arm
            IntegerLiteral 2
            Result
              IntegerLiteral 1
)");
  }

  void checkRecursion()
  {
    // for _ in 0..=4:2 { if true { continue; } else { break; }; }
    auto range = std::make_unique<RangeExpr>(integer(0), integer(4), true);
    range->step = integer(2);
    auto branch = std::make_unique<IfExpr>();
    Block yes{};
    yes.statements.push_back(std::make_unique<ContinueStmt>());
    branch->branches.push_back(IfBranch{std::make_unique<BoolLiteral>(true), std::move(yes), {}});
    branch->otherwise.emplace().statements.push_back(std::make_unique<BreakStmt>());

    Block body{};
    body.statements.push_back(std::make_unique<ExprStmt>(std::move(branch)));
    Block block{};
    block.statements.push_back(
      std::make_unique<ForInStmt>(std::make_unique<WildcardPattern>(), std::move(range), std::move(body)));
    block.tail = std::make_unique<BlockExpr>(Block{});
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

  void checkProgramOutput(const Program &program)
  {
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
  }

  void checkBlocks()
  {
    checkPrint(Program{}, "Program\n");
    checkPrint(mainProgram({}), "Program\n  Fn main\n    Block\n");

    Block withTail{};
    withTail.statements.push_back(let("y", integer(8)));
    withTail.tail = binary(variable("y"), BinaryOp::Div, integer(2));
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
  }
}

int main()
{
  try
  {
    const auto program = makeProgram();
    checkProgram(program);
    checkProgramOutput(program);
    const auto parsed =
      gibc::parser::parse(gibc::lexer::Lexer("fn main() { let x = 2 + 3 * 4; let y = (x - 2) * 2; }").tokenize());
    checkProgram(parsed);
    checkProgramOutput(parsed);
    checkBlocks();
    checkItems();
    checkPatterns();
    checkLiteralPatterns();
    checkRecursion();
    print(program, std::cout);
  }
  catch (const std::exception &error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
