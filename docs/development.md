# GibCC 开发指南

[返回首页](../README.md) · [新版语言指南](language.md) · [旧版 C 子集](legacy/c-subset.md)

## 当前实现

[构建配置](../CMakeLists.txt)只将词法器编入 `gibc_core`。[命令行入口](../src/main.cpp)通过 [CLI11 2.7.2](../lib/CLI11/README.md) 读取一个源文件路径及可选的 `--tokens`。运行 `gibc --help` 可查看参数。

词法器输出的行列号从 1 开始。命令行省略序列末尾的 EOF，扫描成功后一次性输出结果。出现词法错误时，程序将文件名、错误原因和位置写入标准错误流，并以非零状态退出。

### 模块分工

头文件和实现文件分别位于 [include/](../include/) 与 [src/](../src/) 下的同名子目录。除词法器外，其余模块是为旧版 C 子集预留的接口和实现框架。迁移到新版时需要同步更新接口与构建配置。

| 模块 | 主要文件 | 职责 |
| --- | --- | --- |
| [lexer](../src/lexer/) | [token.hpp](../include/lexer/token.hpp)、`lexer.hpp`、`lexer.cpp` | 定义 Token，跟踪游标和源码位置，选择扫描函数 |
| [lexer](../src/lexer/) | `trivia.cpp`、`identifier.cpp`、`number.cpp`、`operator.cpp` | 扫描空白与注释、标识符与关键字、数字、运算符与分隔符 |
| [parser](../src/parser/) | `parser.hpp`、`parser.cpp`、`statement.cpp`、`expression.cpp` | 解析程序结构、语句和表达式，构建 AST |
| [ast](../include/ast/) | `ast.hpp`、`printer.hpp`、`printer.cpp` | 定义带源码位置的节点，打印语法树 |
| [semantic](../src/semantic/) | `symbol_table.hpp/.cpp`、`analyzer.hpp/.cpp` | 管理作用域，绑定名称，检查语义约束 |
| [ir](../src/ir/) | `ir.hpp`、`generator.hpp/.cpp`、`statement.cpp`、`expression.cpp`、`printer.hpp/.cpp` | 定义中间表示，分配临时变量和标签，生成并打印指令 |

### 构建与测试

按[首页](../README.md)的命令构建。第三方头文件随源码提供，可离线构建。CLI11 采用 [BSD-3-Clause](../lib/CLI11/LICENSE)，[nlohmann/json 3.7.3](../lib/nlohmann/json.hpp) 的 MIT 许可见头文件开头。

- 默认构建 [C++ 词法测试](../tests/test_lexer.cpp)，用 nlohmann/json 读取 [lexer_cases.json](../tests/lexer_cases.json)。
- CMake 检测到 Python 3 后还会注册[命令行测试](../tests/test_cli.py)，用标准库将 [sum.c](../examples/sum.c) 的输出与 [sum.tokens](../tests/sum.tokens) 对照。
- 只构建编译器时，在配置命令中加 `-DBUILD_TESTING=OFF`。使用 Visual Studio 等多配置生成器时，构建时加 `--config Debug`，在仓库根目录运行 `./build/Debug/gibc.exe --tokens examples/sum.c`，再进入 `build/` 运行 `ctest -C Debug --output-on-failure`。

## 新版实现顺序

1. 按[词法规则](grammar.md#词法)更新 Token 和扫描器。旧词法器支持块注释，新版只保留行注释。
2. 按[程序结构](grammar.md#程序结构)扩展递归下降解析器和 AST，处理顶层项、类型、语句、表达式与模式。
3. 按[语言指南](language.md)进行名称绑定、类型检查、可变性检查和模式匹配穷尽性检查。
4. 按[翻译规则](lowering.md)生成[三地址码](ir.md)，用[求和示例](lowering.md#完整示例)检查槽位、跳转目标和调用参数。
5. 在 IR 上实现解释执行或后端代码生成。

## 待定设计

新版文档展示了候选写法和相应翻译规则。下表中的四项与后续评审建议一起列入[语法设计议程](decisions.md)，按项记录决议。

| 问题 | 当前建议 |
| --- | --- |
| `for-in` 支持哪些迭代源 | 优先支持范围和列表。字符串、字典和直接遍历元组的支持范围待定。列表中的元组解构是另一种用法 |
| 是否保留 `dict.keys()` 和 `dict.values()` | 建议保留。当前字典迭代方案依赖 `dict_keys` |
| `match` 是否支持或模式 `P1 \| P2` | 建议支持，限 `match` 分支使用 |
| 能否在 `match` 外直接读取枚举字段 | 建议要求先匹配并解构变体 |
