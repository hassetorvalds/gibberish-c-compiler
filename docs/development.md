# GibCC 开发指南

[返回首页](../README.md) · [Gibberish 语言指南](language.md) · [旧版 C 子集](legacy/c-subset.md)

## 当前实现

GibCC 是 Gibberish 的编译器。`gibc` 是命令行程序名，也是编译器的 C++ 命名空间。[构建配置](../CMakeLists.txt)将词法器、诊断和 Token 流编入 `gibc_core`。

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

### 模块分工

头文件和实现文件分别位于 [include/](../include/) 与 [src/](../src/) 下的同名子目录。语法树、语法分析、语义分析和 IR 生成仍待实现。下表列出各模块的计划职责。

| 模块 | 主要文件 | 职责 |
| --- | --- | --- |
| [common](../include/common/) | `source.hpp`、`diagnostic.hpp/.cpp` | 源码位置、范围与诊断 |
| [parser](../src/parser/) | `token_stream.hpp/.cpp` | Token 前瞻、匹配与消费 |
| [lexer](../src/lexer/) | [token.hpp](../include/lexer/token.hpp)、`token.cpp` | 定义 Token，提供类型名称和固定拼写查找 |
| [lexer](../src/lexer/) | `lexer.hpp`、`lexer.cpp` | 跟踪游标和源码位置，选择扫描函数，构造 Token |
| [lexer](../src/lexer/) | `trivia.cpp`、`identifier.cpp`、`operator.cpp` | 跳过空白与行注释，识别名称、保留字、布尔值、通配符、运算符与分隔符 |
| [lexer](../src/lexer/) | `number.cpp`、`literal.cpp` | 扫描数字与元组位置，检查字符、字符串和转义 |
| [parser](../src/parser/) | `parser.hpp`、`parser.cpp`、`statement.cpp`、`expression.cpp` | 解析程序结构、语句和表达式，构建 AST |
| [ast](../include/ast/) | `ast.hpp`、`printer.hpp`、`printer.cpp` | 定义带源码位置的节点，打印语法树 |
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
2. 按[程序结构](grammar.md#程序结构)扩展递归下降解析器和 AST，处理顶层项、类型、语句、表达式与模式。
3. 按[语言指南](language.md)进行名称绑定、类型检查和可变性检查。检查声明和迭代循环的模式是否一定匹配，`match` 不做穷尽性检查。
4. 按[翻译规则](lowering.md)生成[三地址码](ir.md)，用[求和示例](lowering.md#完整示例)检查槽位、跳转目标和调用参数。
5. 在 IR 上实现解释执行或后端代码生成。

## 待定设计

[语法设计议程](decisions.md)中仅第 08 项暂缓。结构体构造和解构沿用 `Point { x, y }`，待有具体使用场景时再评估 `Point.{ x, y }`。控制流头部的构造表达式按[解析约定](grammar.md#解析约定)加括号。
