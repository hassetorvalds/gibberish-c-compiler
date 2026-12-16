# GibCC 开发指南

[返回首页](../README.md) · [Gibberish 语言指南](language.md) · [旧版 C 子集](legacy/c-subset.md)

## 当前实现

GibCC 是 Gibberish 的编译器。`gibc` 是命令行程序名，也是编译器的 C++ 命名空间。[构建配置](../CMakeLists.txt)目前只将词法器编入 `gibc_core`。

[命令行入口](../src/main.cpp)通过 [CLI11 2.7.2](../lib/CLI11/README.md) 读取一个 Gibberish 源文件路径及可选的 `--tokens`。示例使用 `.gib` 扩展名，命令行不限制文件后缀。运行 `gibc --help` 可查看参数。

词法器按 UTF-8 读取源码，行列号从 1 开始。列按 Unicode 标量值计数，制表符占一列，CR、LF 和 CRLF 各算一次换行。Token 保留源码原文，包括引号、转义和数字分隔符。命令行省略序列末尾的 EOF，扫描成功后一次性输出结果。出现词法错误时，程序将文件名、错误原因和位置写入标准错误流，并以非零状态退出。

命令行表格按源码位置和类型名自动调整列宽。`Lexeme` 列完整显示原文，将实际换行、制表符等控制字符显示为转义序列，使每个 Token 各占一行。空文件或仅有空白和注释时不输出表头。

`gibc::Lexer::nextToken()` 每次返回一个 `gibc::Token`，直到 `TokenType::END_OF_FILE`。解析器可以直接匹配 `token.type`，例如 `TokenType::KW_LET`、`TokenType::TYPE_I32` 或 `TokenType::PLUS_ASSIGN`。`token.lexeme` 持有原文，词法器销毁后仍可读取。

[token.def](../include/lexer/token.def) 用 `G_TOKEN(name, spelling)` 列出 Gibberish 的词法单元。`token.hpp` 和 `token.cpp` 分别展开这份清单，生成 `TokenType` 枚举和类型信息表。标识符、数字、字符、字符串、元组位置和 EOF 的拼写栏留空。命令行与测试使用 `tokenTypeName()` 返回的名称，调整枚举顺序不会改变输出。

### 模块分工

头文件和实现文件分别位于 [include/](../include/) 与 [src/](../src/) 下的同名子目录。除词法器外，其余模块仅预留了接口和实现框架。下表列出各模块的计划职责。

| 模块 | 主要文件 | 职责 |
| --- | --- | --- |
| [lexer](../src/lexer/) | [token.hpp](../include/lexer/token.hpp)、`token.def`、`token.cpp` | 定义 Token，提供类型名称和固定拼写查找 |
| [lexer](../src/lexer/) | `lexer.hpp`、`lexer.cpp` | 跟踪游标和源码位置，选择扫描函数，构造 Token |
| [lexer](../src/lexer/) | `trivia.cpp`、`identifier.cpp`、`operator.cpp` | 跳过空白与行注释，识别名称、保留字、布尔值、通配符、运算符与分隔符 |
| [lexer](../src/lexer/) | `number.cpp`、`literal.cpp` | 扫描数字与元组位置，检查字符、字符串和转义 |
| [parser](../src/parser/) | `parser.hpp`、`parser.cpp`、`statement.cpp`、`expression.cpp` | 解析程序结构、语句和表达式，构建 AST |
| [ast](../include/ast/) | `ast.hpp`、`printer.hpp`、`printer.cpp` | 定义带源码位置的节点，打印语法树 |
| [semantic](../src/semantic/) | `symbol_table.hpp/.cpp`、`analyzer.hpp/.cpp` | 管理作用域，绑定名称，检查语义约束 |
| [ir](../src/ir/) | `ir.hpp`、`generator.hpp/.cpp`、`statement.cpp`、`expression.cpp`、`printer.hpp/.cpp` | 定义中间表示，分配临时变量和标签，生成并打印指令 |

### 构建与测试

按[首页](../README.md)的命令构建。第三方头文件随源码提供，可离线构建。CLI11 采用 [BSD-3-Clause](../lib/CLI11/LICENSE)，[nlohmann/json 3.7.3](../lib/nlohmann/json.hpp) 的 MIT 许可见头文件开头。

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
