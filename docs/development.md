# GibCC 开发指南

[返回首页](../README.md) · [Gibberish 语言指南](language.md) · [旧版 C 子集](legacy/c-subset.md)

## 当前实现

GibCC 是 Gibberish 的编译器。`gibc` 是命令行程序名，也是编译器的 C++ 命名空间。[构建配置](../CMakeLists.txt)将词法器、解析器、诊断及 Token 和 AST 打印器编入 `gibc_core`。

[命令行入口](../src/main.cpp)通过 [CLI11 2.7.2](../lib/CLI11/README.md) 读取一个源文件路径。默认模式 `--tokens` 只做词法分析，`--ast` 继续解析并打印语法树，两个选项互斥。示例使用 `.gib` 扩展名，命令行不限制文件后缀。运行 `gibc --help` 可查看参数。

词法器按 UTF-8 读取源码，行列号从 1 开始。列按 Unicode 标量值计数，制表符占一列，CR、LF 和 CRLF 各算一次换行。Token 保留源码原文，包括引号、转义和数字分隔符。命令行省略序列末尾的 EOF，扫描成功后一次性输出结果。出现词法错误时，程序将文件名、错误原因和位置写入标准错误流，并以非零状态退出。

[Token 打印器](../include/lexer/printer.hpp)通过 `gibc::lexer::print(tokens, out)` 输出表格，按源码位置和类型名自动调整列宽。`Lexeme` 列完整显示原文，将实际换行、制表符等控制字符显示为转义序列，使每个 Token 各占一行。空文件或仅有空白和注释时不输出表头。

`gibc::lexer::Lexer::nextToken()` 每次返回一个 `gibc::lexer::Token`，直到 `TokenType::EndOfFile`。解析器可以直接匹配 `token.type`，例如 `TokenType::KwLet`、`TokenType::TypeI32` 或 `TokenType::PlusAssign`。`token.lexeme` 持有原文，词法器销毁后仍可读取。

[token.hpp](../include/lexer/token.hpp) 显式列出 `TokenType`。新增类型时，在 `Count` 之前添加枚举项，并在 [token.cpp](../src/lexer/token.cpp) 中登记类型、显示名和可选的固定拼写。例如 `{T::KwLet, "KW_LET", "let"}` 表示源码中的 `let` 对应 `TokenType::KwLet`，命令行和诊断显示 `KW_LET`。登记顺序不影响查找。编译期会检查类型是否遗漏、重复，以及固定拼写是否冲突。

扫描名称时，`fixedTokenType` 查找完整拼写，因此 `letx` 是一个标识符。扫描符号时，`longestFixedToken` 从同一首字节的候选项中选取最长前缀，例如 `..=` 优先于 `..` 和 `.`。新增符号无需调整扫描长度。

### 前端接口

[SourceLocation 与 SourceRange](../include/utils/source.hpp) 由 Token 和 AST 节点按值保存。`offset` 是从 0 开始的字节偏移，范围为左闭右开。例如，一条声明的范围从 `let` 的起点到分号的终点。

```cpp
#include "lexer/lexer.hpp"
#include "parser/token_stream.hpp"

void example()
{
  using gibc::lexer::TokenType;
  const auto tokens = gibc::lexer::Lexer("let x = 1;").tokenize();
  gibc::parser::TokenStream stream(tokens);
  const auto &start = stream.expect(TokenType::KwLet);
  const auto &name = stream.expect(TokenType::Identifier);
  stream.expect(TokenType::Assign);
  stream.expect(TokenType::IntegerLiteral);
  const auto &end = stream.expect(TokenType::Semicolon);
  stream.expect(TokenType::EndOfFile);

  // name.lexeme 为 "x"，声明的范围为 [0, 10)。
  // 构造 AST 时复制名字和范围，避免保留对 Token 的引用。
  // gibc::SourceRange range{start.range.begin, end.range.end};
}
```

`Lexer::tokenize()` 从当前光标扫描到结束，结果包含唯一的末尾 EOF。[TokenStream](../include/parser/token_stream.hpp) 借用这份列表。列表必须比流和返回的引用存活更久，期间不要修改列表。拆分 `>=` 产生的赋值号由流保存，其引用只在流存活期间有效。

| 操作 | 行为 |
| --- | --- |
| `peek(n)` | 查看后面第 n 个 Token，默认 0 表示当前项，越界返回 EOF |
| `check(type)`、`atEnd()` | 检查当前类型或是否到达 EOF，不移动 |
| `advance()` | 返回当前项并前进，遇 EOF 停留在原处 |
| `match(type)` | 匹配时消费并返回 true，失败返回 false，适合可选项 |
| `expect(type)` | 匹配时返回并消费当前项，失败在当前位置抛出语法诊断 |
| `expectTypeClose()` | 消费容器类型的 `>`，遇到 `>=` 时留下 `=`，原 Token 列表不变 |
| `position()`、`previousEnd()` | 分别返回当前项的起点和已消费部分的终点 |
| `rangeFrom(start)` | 返回从 `start` 到 `previousEnd()` 的左闭右开范围 |

每次调用 `parser::parse(tokens)` 都会创建一个独立的 `Parser`。它持有一个 `TokenStream`，各条语法规则共用这条流。解析节点时先用 `stream.position()` 记录起点，消费完最后一个符号后用 `stream.rangeFrom(start)` 取得范围。

词法器和解析器用 `fail(message)` 在当前位置报错，也可用 `fail(location, message)` 指定位置。解析器的 `expected(what)` 会补充当前 Token 的类型。

[Diagnostic](../include/utils/diagnostic.hpp) 通过 `stage`、`location` 和 `what()` 分别提供编译阶段、源码位置和错误原因。命令行捕获首个诊断，用 [formatDiagnostic(error, path)](../src/utils/diagnostic.cpp) 生成完整消息，例如 `demo.gib: Parser error: expected SEMICOLON, got END_OF_FILE at 1:10`。

### 语法分析

[Parser](../src/parser/parser_impl.hpp) 按[文法](grammar.md)递归下降。每条规则消费自己的结束符。逗号列表由 `CommaList::next()` 消费逗号和结束符，循环体只读取一个元素。调用表达式在循环结束后读取 `trailingComma()`，供名称解析判断单字段位置变体的实参写法。

[表达式](../src/parser/expression.cpp)按优先级解析二元运算。右操作数只吸收优先级更高的运算，同级运算留给当前层从左向右处理。比较和区间各自禁止连续使用。控制流头部使用 `ExprContext::Header`，把紧跟名字的左花括号留给后面的块。括号内部恢复普通表达式规则。

[块和字典](../src/parser/block.cpp)共用左花括号。表达式位置的 `{:}` 表示空字典。首个 `OrExpr` 后紧跟冒号时，它是字典的第一个键。否则继续解析区间、赋值或块尾表达式。例如 `{ 0..10:2 }` 中的冒号引出步长。

`ParsedExpr` 在解析期间记录表达式独立成句时能否省略分号。独立的块、`if` 和 `match` 可以省略分号，分组、调用和运算会形成新的表达式。换行本身不结束表达式。例如 `if c { return 0; } -1` 会解析为减法，要让 `-1` 成为块尾表达式，应写成 `if c { return 0; }; -1`。

### AST 数据结构

包含 [ast/ast.hpp](../include/ast/ast.hpp) 即可使用 `gibc::ast` 下的节点。定义覆盖[完整文法](grammar.md)，各阶段可按 [P0](mvp.md) 的范围逐步实现。手工构造成功只说明 AST 能表示对应结构，不能代替语法和语义检查。

[Node](../include/ast/node.hpp) 保存左闭右开的源码范围 `range`，提供虚析构函数和只读访问入口 `accept`。按语法位置选择对应的抽象基类，父节点通过 `std::unique_ptr` 独占多态子节点。名字、参数、字段和块等固定结构按值保存。

| 基类 | 指针 | 用途 |
| --- | --- | --- |
| [Item](../include/ast/ast.hpp) | `ItemPtr` | `Program::items` 按源码顺序保存函数、结构体、枚举和实现块。方法的接收者与普通参数分开 |
| [Stmt](../include/ast/statement.hpp) | `StmtPtr` | `Block::statements` 保存声明、赋值、表达式语句、循环和跳转 |
| [Expr](../include/ast/expression.hpp) | `ExprPtr` | 表示[字面量](../include/ast/literal.hpp)、变量、运算、调用、容器、块、条件和匹配等 |
| [Pattern](../include/ast/pattern.hpp) | `PatternPtr` | 用于声明、迭代和匹配。裸名字绑定使用 `BindingPattern`，通配符使用 `WildcardPattern` |
| [Type](../include/ast/types.hpp) | `TypePtr` | 区分基本类型、具名类型、列表、字典、元组和记录 |

具体节点的类名以所属类别结尾，例如 `DeclStmt`、`VariableExpr` 和 `WildcardPattern`。字面量统一使用 `Literal` 后缀，例如 `IntegerLiteral`。

下面构造 `fn main() { let x = 42; }`，省略实际源码位置。解析时应复制标识符文本和范围，符号编号留给名称解析填写。

```cpp
#include "ast/ast.hpp"

#include <memory>
#include <utility>

gibc::ast::Program example()
{
  using namespace gibc::ast;
  Program program{};
  auto mainFn = std::make_unique<FnItem>(Name{"main", {}});
  auto x = std::make_unique<BindingPattern>(Name{"x", {}});
  auto value = std::make_unique<IntegerLiteral>(42);
  mainFn->body.statements.push_back(
    std::make_unique<DeclStmt>(BindingKind::Let, std::move(x), std::move(value)));
  program.items.push_back(std::move(mainFn));
  return program;
}
```

**可选节点**　`DeclStmt::annotation` 标注整个模式。它与 `FnItem::returnType`、`Block::tail`、`ReturnStmt::value`、`RangeExpr::step` 和 `MatchArm::guard` 都允许为空。带分号的表达式放入 `ExprStmt`，块末尾取值的表达式单独保存在 `tail`。

**遍历**　通过 `node.accept(visitor)` 调用具体节点对应的 `visit` 重载。新增具体节点时，在 [Visitor](../include/ast/visitor.hpp) 中声明对应的重载，并在[打印器](../src/ast/printer.cpp)等访问者中实现它。

**构造约定**

- 整数保存无符号幅值。负号在表达式中使用 `UnaryExpr`，在模式中使用 `NegativePattern`。后者只接收 `NumericLiteral`，即整数或浮点数字面量。目标类型的边界检查要考虑负号。字符和字符串分别保存解码后的 Unicode 标量和 UTF-8 文本。
- 字段简写展开成同名的字段与变量或绑定。普通变量使用 `VariableExpr`，双段路径表达式使用 `PathExpr` 保存 `QualifiedPath`。调用、方法调用和位置变体构造共用 `CallExpr`，保留 `trailingComma` 供名称解析后检查单字段位置变体。
- 分组括号通过树形结构体现。`()` 用单元节点，`(x,)` 用单元素元组。零字段位置变体的载荷为空元组，空记录变体的载荷为空记录。两者在声明和模式中也分别保留。
- `IfExpr::branches` 首项是 `if`，随后依次为 `elif`。缺少 `else` 时 `otherwise` 为空。`MatchExpr` 单独保存被匹配的表达式，每个分支独立保存模式、可选守卫与结果。

### AST 打印

[打印器](../include/ast/printer.hpp)通过 `gibc::ast::print(program, out)` 输出已有的程序树。`out` 可传入 `std::cout` 或 `std::ostringstream`。输出采用前序遍历，每层缩进两个空格。二元表达式先打印左子树，再打印右子树。块中的语句按源码顺序输出，尾表达式单独标为 `Tail`。

`gibc --ast examples/sum.gib` 先调用 [`gibc::parser::parse(tokens)`](../include/parser/parser.hpp) 构建整个程序树，成功后才打印。空程序只输出 `Program`。解析器复制名称、字面量和源码范围，返回的 AST 可以独立于 Token 列表使用。名称绑定、类型检查和入口签名检查留给语义分析。

[AST 测试](../tests/test_ast.cpp)分别用手工构造和解析源码得到 P0 示例的语法树，核对节点结构和打印结果。构建后在构建目录中运行 `ctest -V -R '^ast$'` 可查看树形输出。

### 模块分工

公开头文件位于 [include/](../include/)，实现文件位于 [src/](../src/)。语义分析和 IR 生成仍待实现。

`utils` 提供跨模块使用的类型和函数，不依赖 Lexer、Parser 或 AST。词法器和解析器共用 `decodeUtf8` 与 `decodeEscape`，分别负责跟踪源码位置和构造字面量。两个打印器共用 `writeEscaped`，由调用方选择输出风格。Token 保留原文中的引号和反斜杠，AST 则转义解码后的双引号和反斜杠，并用十六进制显示控制字符。

| 模块 | 主要文件 | 职责 |
| --- | --- | --- |
| [utils](../include/utils/) | [source.hpp](../include/utils/source.hpp) | 定义源码位置和范围 |
| [utils](../src/utils/) | [diagnostic.hpp](../include/utils/diagnostic.hpp)、[diagnostic.cpp](../src/utils/diagnostic.cpp) | 保存错误信息，按需格式化 |
| [utils](../src/utils/) | [utf8.hpp](../include/utils/utf8.hpp)、[utf8.cpp](../src/utils/utf8.cpp) | 校验 Unicode 标量，解码和编码 UTF-8 |
| [utils](../src/utils/) | [escape.hpp](../include/utils/escape.hpp)、[escape.cpp](../src/utils/escape.cpp) | 解码字面量转义，按打印风格转义文本 |
| [lexer](../src/lexer/) | [token.hpp](../include/lexer/token.hpp)、`token.cpp` | 定义 Token，提供类型名称和固定拼写查找 |
| [lexer](../src/lexer/) | [lexer.hpp](../include/lexer/lexer.hpp)、`lexer.cpp` | 跳过空白和行注释，识别名称与符号，分派扫描规则并构造 Token |
| [lexer](../src/lexer/) | [cursor.hpp](../include/lexer/cursor.hpp)、`cursor.cpp` | 持有源码，按字节前瞻，按 Unicode 标量前进，提供源码切片 |
| [lexer](../src/lexer/) | `number.cpp`、`literal.cpp` | 扫描数字与元组位置，检查字符、字符串和转义 |
| [lexer](../src/lexer/) | `printer.hpp/.cpp` | 排版 Token 表格，转义原文中的控制字符 |
| [parser](../src/parser/) | `token_stream.hpp/.cpp` | Token 前瞻、匹配与消费 |
| [parser](../src/parser/) | `parser.hpp`、`parser_impl.hpp`、`parser.cpp` | 提供解析入口，读取名称、路径和逗号分隔的列表 |
| [parser](../src/parser/) | `item.cpp`、`type.cpp` | 解析顶层项、方法、类型和变体载荷 |
| [parser](../src/parser/) | `block.cpp`、`statement.cpp` | 区分块与字典，解析语句和块尾表达式 |
| [parser](../src/parser/) | `expression.cpp`、`primary.cpp` | 解析运算、后缀和基本表达式 |
| [parser](../src/parser/) | `literal.cpp`、`pattern.cpp` | 解码字面量和元组下标，解析模式 |
| [ast](../include/ast/) | `ast.hpp`、`node.hpp`、`visitor.hpp`、`printer.hpp`、`printer.cpp` | 定义带源码位置的节点，打印语法树 |
| [semantic](../src/semantic/) | `symbol_table.hpp/.cpp`、`analyzer.hpp/.cpp` | 管理作用域，绑定名称，检查语义约束 |
| [ir](../src/ir/) | `ir.hpp`、`generator.hpp/.cpp`、`statement.cpp`、`expression.cpp`、`printer.hpp/.cpp` | 定义中间表示，分配临时变量和标签，生成并打印指令 |

### 构建与测试

按[首页](../README.md)的命令构建。第三方头文件随源码提供，可离线构建。CLI11 采用 [BSD-3-Clause](../lib/CLI11/LICENSE)，[nlohmann/json 3.7.3](../lib/nlohmann/json.hpp) 的 MIT 许可见头文件开头。

- [前端测试](../tests/test_frontend.cpp)覆盖源码范围、诊断、Token 流与 EOF 边界。
- [词法测试](../tests/test_lexer.cpp)读取 [lexer_cases.json](../tests/lexer_cases.json)。成功用例核对 Token 列表。错误用例检查词法阶段、非空原因和位置，`expected` 对象中的 `offset`、`line` 和 `column` 分别表示字节偏移、行号和列号。
- [解析器测试](../tests/test_parser.cpp)覆盖源码范围、表达式优先级、模式、字面量和错误输入。
- CMake 检测到 Python 3 后还会注册[命令行测试](../tests/test_cli.py)，将 [sum.gib](../examples/sum.gib) 的输出与 [sum.tokens](../tests/sum.tokens) 和 [sum.ast](../tests/sum.ast) 对照。
- 只构建编译器时，在配置命令中加 `-DBUILD_TESTING=OFF`。使用 Visual Studio 等多配置生成器时，构建时加 `--config Debug`，在仓库根目录运行 `./build/Debug/gibc.exe --tokens examples/sum.gib`，再进入 `build/` 运行 `ctest -C Debug --output-on-failure`。

## 实现顺序

1. 已按[词法规则](grammar.md#词法)实现 Token 和扫描器。Gibberish 只支持 `//` 行注释，`/*` 和 `*/` 中的符号分别按运算符扫描。
2. 已用递归下降解析器构建 AST，支持 [P0](mvp.md) 和[求和示例](../examples/sum.gib)。
3. 按[语言指南](language.md)进行名称绑定、类型检查和可变性检查。检查声明和迭代循环的模式是否一定匹配，`match` 不做穷尽性检查。
4. 按[翻译规则](lowering.md)生成[三地址码](ir.md)，用[求和示例](lowering.md#完整示例)检查槽位、跳转目标和调用参数。
5. 在 IR 上实现解释执行或后端代码生成。

## 待定设计

[语法设计议程](decisions.md)中仅第 08 项暂缓。结构体构造和解构沿用 `Point { x, y }`，待有具体使用场景时再评估 `Point.{ x, y }`。控制流头部的构造表达式按[解析约定](grammar.md#解析约定)加括号。
