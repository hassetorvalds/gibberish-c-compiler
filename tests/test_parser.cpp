#include "utils/diagnostic.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"

#include <iostream>
#include <stdexcept>

namespace
{
  using namespace gibc;
  using namespace gibc::ast;
  using lexer::Lexer;
  using lexer::TokenType;

  void require(bool condition, const char *message)
  {
    if (!condition)
      throw std::logic_error(message);
  }

  template <class Expected, class Base> const Expected &node(const std::unique_ptr<Base> &ptr)
  {
    const auto *result = dynamic_cast<const Expected *>(ptr.get());
    require(result, "unexpected AST node");
    return *result;
  }

  Program parse(const std::string &source)
  {
    return parser::parse(Lexer(source).tokenize());
  }

  void checkRanges()
  {
    const std::string source = "fn f() {\n  let xs: list<list<i32>>=[[1]];\n  xs[0][0] >= 1\n}";
    const auto tokens = Lexer(source).tokenize();
    const auto program = parser::parse(tokens);
    const auto &fn = node<FnItem>(program.items.at(0));
    const auto &decl = node<DeclStmt>(fn.body.statements.at(0));
    const auto &type = node<ListType>(decl.annotation);
    require(type.range.begin.offset == source.find("list") && type.range.end.offset == source.find('='),
            "container type should end between > and =");
    require(decl.range.begin.line == 2 && decl.range.begin.column == 3 && decl.range.end.offset == source.find(';') + 1,
            "incorrect declaration range");
    require(node<BinaryExpr>(fn.body.tail).op == BinaryOp::Ge, "comparison split outside type");
    require(fn.range.end.offset == source.size(), "function range missing closing brace");
    for (const auto &token : tokens)
      if (token.lexeme == ">=")
        require(token.type == TokenType::GREATER_EQUAL, "parser changed lexer output");
  }

  void checkExpressions()
  {
    const auto program = parse(R"(fn f() {
      let d = {"steps": 0..=8:2,};
      let b = { 0..10:2 };
      while x < y && y != 0 { x += 1; }
      if x { return; }
      f(x,).0[1] - y - z
    })");
    const auto &body = node<FnItem>(program.items.at(0)).body;
    const auto &dict = node<DictExpr>(node<DeclStmt>(body.statements.at(0)).initializer);
    const auto &range = node<RangeExpr>(dict.entries.at(0).value);
    require(range.inclusive && node<IntegerLiteral>(range.step).value == 2, "missing range step");
    const auto &block = node<BlockExpr>(node<DeclStmt>(body.statements.at(1)).initializer);
    require(!node<RangeExpr>(block.body.tail).inclusive, "range parsed as dictionary");
    const auto &loop = node<WhileStmt>(body.statements.at(2));
    require(node<BinaryExpr>(loop.condition).op == BinaryOp::And, "incorrect comparison precedence");
    node<IfExpr>(node<ExprStmt>(body.statements.at(3)).expression);
    const auto &sub = node<BinaryExpr>(node<BinaryExpr>(body.tail).left);
    const auto &index = node<IndexExpr>(sub.left);
    require(node<CallExpr>(node<TupleIndexExpr>(index.object).object).trailingComma, "lost argument comma");
  }

  void checkPatterns()
  {
    const auto program = parse(R"(
      struct Point { x: i32, y: i32 }
      enum E { None(), Some(Point,), Named |x: i32| }
      impl E {
        fn value(var self) -> i32 {
          match self {
            E::Some(Point { x, y: _ },) if x > 0 => x,
            E::Named |x| => x,
            _ => 0,
          }
        }
      }
    )");
    const auto &fn = node<ImplItem>(program.items.at(2)).functions.at(0);
    require(fn.receiver && fn.receiver->isMutable, "missing receiver");
    const auto &arms = node<MatchExpr>(fn.body.tail).arms;
    const auto &tuple = node<TuplePattern>(node<VariantPattern>(arms.at(0).pattern).payload);
    const auto &point = node<StructPattern>(tuple.elements.at(0));
    require(arms.at(0).guard && node<BindingPattern>(point.fields.at(0).binding).name.text == "x", "lost binding");
    node<WildcardPattern>(point.fields.at(1).binding);
    node<RecordPattern>(node<VariantPattern>(arms.at(1).pattern).payload);
  }

  void checkLiterals()
  {
    const auto program = parse(u8R"(fn f() { (0xF_F, 1_2.5e1, '🙂', "中\n\u{1F642}\0", true) })");
    const auto &values = node<TupleExpr>(node<FnItem>(program.items.at(0)).body.tail).elements;
    require(node<IntegerLiteral>(values.at(0)).value == 255, "hexadecimal literal");
    require(node<FloatLiteral>(values.at(1)).value == 125, "floating-point literal");
    require(node<CharLiteral>(values.at(2)).value == 0x1F642, "character literal");
    require(node<StringLiteral>(values.at(3)).value == std::string(u8"中\n🙂") + '\0', "string escapes");
    require(node<BoolLiteral>(values.at(4)).value, "boolean literal");
  }

  void checkErrors()
  {
    for (const auto *source :
         {"fn f() { ({}) x; }", "fn f() { 1 < 2 == 3 }", "fn f() { 1..2..3 }", "fn f() { x = y = 1; }",
          "fn f() { let (x) = y; }", "fn f() { let x = ; }", "fn f() { let x = 1;", "fn f(self) {}",
          "enum E { V(i32) }", "fn f() { 18446744073709551616 }"})
    {
      try
      {
        parse(source);
        throw std::logic_error(std::string("accepted invalid input: ") + source);
      }
      catch (const Diagnostic &error)
      {
        require(error.stage == Stage::Parser, "wrong diagnostic stage");
      }
    }
  }
}

int main()
{
  try
  {
    checkRanges();
    checkExpressions();
    checkPatterns();
    checkLiterals();
    checkErrors();
  }
  catch (const std::exception &error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
