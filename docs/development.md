# GibCC 开发指南

[返回首页](../README.md) · [Gibberish 语言指南](language.md) · [旧版 C 子集](legacy/c-subset.md)

## 当前实现

GibCC 是 Gibberish 的编译器。`gibc` 是命令行程序名，也是编译器的 C++ 命名空间。[构建配置](../CMakeLists.txt)将词法器、诊断、Token 流和 AST 打印器编入 `gibc_core`。

[命令行入口](../src/main.cpp)通过 [CLI11 2.7.2](../lib/CLI11/README.md) 读取一个 Gibberish 源文件路径及可选的 `--tokens`。示例使用 `.gib` 扩展名，命令行不限制文件后缀。运行 `gibc --help` 可查看参数。

词法器按 UTF-8 读取源码，行列号从 1 开始。列按 Unicode 标量值计数，制表符占一列，CR、LF 和 CRLF 各算一次换行。Token 保留源码原文，包括引号、转义和数字分隔符。命令行省略序列末尾的 EOF，扫描成功后一次性输出结果。出现词法错误时，程序将文件名、错误原因和位置写入标准错误流，并以非零状态退出。

命令行表格按源码位置和类型名自动调整列宽。`Lexeme` 列完整显示原文，将实际换行、制表符等控制字符显示为转义序列，使每个 Token 各占一行。空文件或仅有空白和注释时不输出表头。

`gibc::Lexer::nextToken()` 每次返回一个 `gibc::Token`，直到 `TokenType::END_OF_FILE`。解析器可以直接匹配 `token.type`，例如 `TokenType::KW_LET`、`TokenType::TYPE_I32` 或 `TokenType::PLUS_ASSIGN`。`token.lexeme` 持有原文，词法器销毁后仍可读取。

[token.hpp](../include/lexer/token.hpp) 直接列出 `TokenType` 的枚举项。[token.cpp](../src/lexer/token.cpp) 按枚举顺序保存类型名和固定拼写。增删或调整枚举项时，需要同步更新这张表。没有固定拼写的 Token 和 EOF 使用空字符串。

### 前端接口

[SourceLocation 与 SourceRange](../include/common/source.hpp) 可直接按值保存在 AST 节点中。原有的 `token.line` 和 `token.column` 改为 `token.range.begin.line` 和 `token.range.begin.column`。`offset` 是从 0 开始的字节偏移，范围为左闭右开。声明的范围可由 `let` 的起点和分号的终点组成。

```cpp
#include "lexer/lexer.hpp"
#include "parser/token_stream.hpp"

void example()
{
  using gibc::TokenType;
  const auto tokens = gibc::Lexer("let x = 1;").tokenize();
  gibc::parser::TokenStream stream(tokens);
  const auto &start = stream.expect(TokenType::KW_LET);
  const auto &name = stream.expect(TokenType::IDENTIFIER);
  stream.expect(TokenType::ASSIGN);
  stream.expect(TokenType::INTEGER_LITERAL);
  const auto &end = stream.expect(TokenType::SEMICOLON);
  stream.expect(TokenType::END_OF_FILE);

  // name.lexeme 为 "x"，声明的范围为 [0, 10)。
  // 构造 AST 时复制名字和范围，避免保留对 Token 的引用。
  // gibc::SourceRange range{start.range.begin, end.range.end};
}
```

`Lexer::tokenize()` 从当前光标扫描到结束，结果包含唯一的末尾 EOF。[TokenStream](../include/parser/token_stream.hpp) 借用这份列表。列表必须比流和返回的引用存活更久，期间不要修改列表。解析器可直接用 `parse` 收到的列表构造流。

| 操作 | 行为 |
| --- | --- |
| `peek(n)` | 查看后面第 n 个 Token，默认 0 表示当前项，越界返回 EOF |
| `check(type)`、`atEnd()` | 检查当前类型或是否到达 EOF，不移动 |
| `advance()` | 返回当前项并前进，遇 EOF 停留在原处 |
| `match(type)` | 匹配时消费并返回 true，失败返回 false，适合可选项 |
| `expect(type)` | 匹配时返回并消费当前项，失败在当前位置抛出语法诊断 |

[Diagnostic](../include/common/diagnostic.hpp) 携带编译阶段和源码位置。语义分析可用 `throw gibc::Diagnostic(gibc::Stage::Semantic, location, "undefined variable");`。命令行统一捕获首个诊断，用 `error.format(path)` 补充文件名，例如 `demo.gib: Parser error: expected SEMICOLON, got END_OF_FILE at 1:10`。

### AST 数据结构

包含 [ast/ast.hpp](../include/ast/ast.hpp) 即可使用 `gibc::ast` 下的节点。定义覆盖[完整文法](grammar.md)，各阶段可按 [P0](mvp.md) 的范围逐步实现。手工构造成功只说明 AST 能表示对应结构，不能代替语法和语义检查。

| 入口 | 表示方式 |
| --- | --- |
| [名称和类型](../include/ast/types.hpp) | `Name` 保留名字、范围和可选符号编号。`Type` 区分基本类型、具名类型、列表、字典、元组和记录 |
| [模式](../include/ast/pattern.hpp) | `Pattern` 用于声明、迭代和匹配。裸名字绑定使用 `Name`，通配符使用 `Wildcard`，负数模式只允许整数或浮点数 |
| 顶层 | `Program::items` 按源码顺序保存函数、结构体、枚举和实现块。`FnItem::receiver` 区分方法和普通函数，接收者与普通参数分开 |
| 语句 | `Stmt` 覆盖声明、赋值、表达式语句、三类循环、返回、跳出与继续。`Decl::annotation` 标注整个模式 |
| 表达式 | `Expr` 覆盖字面量、变量与限定路径、运算、转换、后缀访问、调用、容器与构造、区间、块、条件和匹配 |

**P0 迁移**　原来的 `Program::body` 移到 `FnItem::body`。原来的 `Decl::name` 改为 `Decl::pattern`。下例省略实际源码位置，构造 `fn main() { let x = 42; }`。

```cpp
using namespace gibc::ast;
Decl x{BindingKind::Let, Pattern{Name{"x", {}}}, std::nullopt, Expr{IntegerLiteral{42, {}}}, {}};
Block body{};
body.statements.push_back(Stmt{std::move(x)});
FnItem mainFn{Name{"main", {}}, std::nullopt, {}, std::nullopt, std::move(body), {}};
Program program{};
program.items.push_back(Item{std::move(mainFn)});
```

**所有权与位置**　按值构造节点并移动进父节点或有序列表。直接递归的边用 `std::unique_ptr`，例如 `Expr` 中的块和二元运算的操作数。仅区间步长与 `else` 的指针可为空。`Block::tail` 是可选值。带分号的表达式放入 `ExprStmt`，块末尾取值的表达式单独保存在 `tail`。具体节点使用左闭右开的 `SourceRange`。解析时复制标识符文本和范围，符号编号留给名称解析填写。

**构造约定**

- 整数保存无符号幅值。负号在表达式中使用 `UnaryExpr`，在模式中使用 `NegativePattern`，目标类型的边界检查要考虑负号。字符和字符串分别保存解码后的 Unicode 标量和 UTF-8 文本。
- 字段简写展开成同名的字段与变量或绑定。普通路径使用 `Variable`，双段路径使用 `QualifiedPath`。调用、方法调用和位置变体构造共用 `CallExpr`，保留 `trailingComma` 供名称解析后检查单字段位置变体。
- 分组括号通过树形结构体现。`()` 用单元节点，`(x,)` 用单元素元组。零字段位置变体的载荷为空元组，空记录变体的载荷为空记录。两者在声明和模式中也分别保留。
- `IfExpr::branches` 首项是 `if`，随后依次为 `elif`。缺少 `else` 时 `otherwise` 为空。`MatchExpr` 单独保存被匹配的表达式，每个分支独立保存模式、可选守卫与结果。

### AST 打印

[打印器](../include/ast/printer.hpp)通过 `gibc::ast::print(program, out)` 输出已有的程序树。`out` 可传入 `std::cout` 或 `std::ostringstream`。输出采用前序遍历，每层缩进两个空格。二元表达式先打印左子树，再打印右子树。块中的语句按源码顺序输出，尾表达式单独标为 `Tail`。

[AST 测试](../tests/test_ast.cpp)手动构造 P0 示例并逐行核对预期输出。构建后在构建目录中运行 `ctest -V -R '^ast$'` 可查看树形输出。从源文件生成 AST 的 `--ast` 选项仍需接入解析器。

### 模块分工

头文件和实现文件分别位于 [include/](../include/) 与 [src/](../src/) 下的同名子目录。AST 节点和打印器已实现，语法分析、语义分析和 IR 生成仍待实现。下表列出各模块的计划职责。

| 模块 | 主要文件 | 职责 |
| --- | --- | --- |
| [common](../include/common/) | `source.hpp`、`diagnostic.hpp/.cpp` | 源码位置、范围与诊断 |
| [parser](../src/parser/) | `token_stream.hpp/.cpp` | Token 前瞻、匹配与消费 |
| [lexer](../src/lexer/) | [token.hpp](../include/lexer/token.hpp)、`token.cpp` | 定义 Token，提供类型名称和固定拼写查找 |
| [lexer](../src/lexer/) | `lexer.hpp`、`lexer.cpp` | 跟踪游标和源码位置，选择扫描函数，构造 Token |
| [lexer](../src/lexer/) | `trivia.cpp`、`identifier.cpp`、`operator.cpp` | 跳过空白与行注释，识别名称、保留字、布尔值、通配符、运算符与分隔符 |
| [lexer](../src/lexer/) | `number.cpp`、`literal.cpp` | 扫描数字与元组位置，检查字符、字符串和转义 |
| [parser](../src/parser/) | `parser.hpp`、`parser.cpp`、`statement.cpp`、`expression.cpp` | 解析程序结构、语句和表达式，构建 AST |
| [ast](../include/ast/) | `types.hpp`、`pattern.hpp`、`ast.hpp`、`printer.hpp`、`printer.cpp` | 定义带源码位置的节点，打印语法树 |
| [semantic](../src/semantic/) | `symbol_table.hpp/.cpp`、`analyzer.hpp/.cpp` | 管理作用域，绑定名称，检查语义约束 |
| [ir](../src/ir/) | `ir.hpp`、`generator.hpp/.cpp`、`statement.cpp`、`expression.cpp`、`printer.hpp/.cpp` | 定义中间表示，分配临时变量和标签，生成并打印指令 |

### 构建与测试

按[首页](../README.md)的命令构建。第三方头文件随源码提供，可离线构建。CLI11 采用 [BSD-3-Clause](../lib/CLI11/LICENSE)，[nlohmann/json 3.7.3](../lib/nlohmann/json.hpp) 的 MIT 许可见头文件开头。

- [前端测试](../tests/test_frontend.cpp)覆盖源码范围、诊断、Token 流与 EOF 边界。
- 默认构建 [C++ 词法测试](../tests/test_lexer.cpp)，用 nlohmann/json 读取 [lexer_cases.json](../tests/lexer_cases.json)。
- CMake 检测到 Python 3 后还会注册[命令行测试](../tests/test_cli.py)，用标准库将 [sum.gib](../examples/sum.gib) 的输出与 [sum.tokens](../tests/sum.tokens) 对照。
- 只构建编译器时，在配置命令中加 `-DBUILD_TESTING=OFF`。使用 Visual Studio 等多配置生成器时，构建时加 `--config Debug`，在仓库根目录运行 `./build/Debug/gibc.exe --tokens examples/sum.gib`，再进入 `build/` 运行 `ctest -C Debug --output-on-failure`。

## 实现顺序

1. 已按[词法规则](grammar.md#词法)实现 Token 和扫描器。Gibberish 只支持 `//` 行注释，`/*` 和 `*/` 中的符号分别按运算符扫描。
2. 先用递归下降解析器构建 [P0](mvp.md) 所需的 AST，再按[程序结构](grammar.md#程序结构)逐步扩展。
3. 按[语言指南](language.md)进行名称绑定、类型检查和可变性检查。检查声明和迭代循环的模式是否一定匹配，`match` 不做穷尽性检查。
4. 按[翻译规则](lowering.md)生成[三地址码](ir.md)，用[求和示例](lowering.md#完整示例)检查槽位、跳转目标和调用参数。
5. 在 IR 上实现解释执行或后端代码生成。

## 待定设计

[语法设计议程](decisions.md)中仅第 08 项暂缓。结构体构造和解构沿用 `Point { x, y }`，待有具体使用场景时再评估 `Point.{ x, y }`。控制流头部的构造表达式按[解析约定](grammar.md#解析约定)加括号。
