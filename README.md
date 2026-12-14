# Gibberish C Compiler (GibCC)

GibCC 是一个用 C++17 编写的命令行编译器项目。首版目标是读取单个 C 子集源文件，完成词法分析、语法分析和语义检查，生成可读的三地址码。汇编后端留作后续扩展。

> **项目状态**　已实现词法分析、`gibc --tokens` 和相应的回归测试。已为语法分析、AST、语义分析和三地址码生成预留文件与接口，具体功能待实现。

## 构建与测试

需要支持 C++17 的编译器、CMake 3.16 或更高版本，以及 Make、Ninja 等构建工具。第三方头文件随源码提供，可离线构建。在仓库根目录运行以下命令（以单配置生成器为例）。

```sh
cmake -S . -B build
cmake --build build
./build/gibc --tokens examples/sum.c
ctest --test-dir build --output-on-failure
```

默认构建 C++ 词法测试。CMake 检测到 Python 3 时还会注册命令行测试，只使用 Python 标准库。CMake 3.16 到 3.19 用户可进入 `build/` 后运行 `ctest --output-on-failure`。仅构建编译器可在配置时加 `-DBUILD_TESTING=OFF`。

## 项目结构与依赖

| 路径 | 用途 |
| --- | --- |
| `include/`、`src/` | 按模块分别存放头文件与实现文件，详见下方的文件分工 |
| `src/main.cpp` | `gibc` 命令行入口，使用 [CLI11 2.7.2](lib/CLI11/README.md) 解析参数 |
| `lib/` | 第三方单头文件库及其 CMake 目标。CLI11 使用 [BSD-3-Clause](lib/CLI11/LICENSE)，[nlohmann/json 3.7.3](lib/nlohmann/json.hpp) 的 MIT 许可见头文件开头 |
| `examples/sum.c` | 下文的求和示例，原路径为 `Lexers/Test/test1.c` |
| `tests/` | C++ 测试使用 nlohmann/json 读取 `lexer_cases.json`，Python 测试将命令行输出与 `sum.tokens` 对照 |
| `docs/grammar.md` | C 子集的词法、语法与语义规范 |

### 文件分工

下表中的头文件位于 `include/<模块>/`，实现文件位于 `src/<模块>/`。目前只有词法器编入 `gibc_core`。其余模块的头文件给出拟定接口，`.cpp` 中的 TODO 说明每个文件要实现的规则。实现后将对应源文件加入根目录的 `CMakeLists.txt`。

| 模块 | 文件 | 职责 |
| --- | --- | --- |
| `lexer` | `token.hpp` | 定义 Token 类型、原文和起始位置，可供解析器单独引用 |
| `lexer` | `lexer.hpp`、`lexer.cpp` | 管理游标、行列和错误位置，按首字符选择扫描函数 |
| `lexer` | `trivia.cpp` | 跳过空白和注释，保留作为除号的 `/` |
| `lexer` | `identifier.cpp`、`number.cpp`、`operator.cpp` | 分别处理标识符与关键字、十进制整数、运算符与分隔符 |
| `parser` | `parser.hpp`、`parser.cpp` | 消费以 EOF 结尾的 Token 序列，检查函数头，构建 `ast::Program` |
| `parser` | `statement.cpp`、`expression.cpp` | 分别解析块、声明与语句，以及按优先级分层的表达式 |
| `ast` | `ast.hpp`、`printer.hpp`、`printer.cpp` | 定义带源码位置的节点，按层级打印语法树 |
| `semantic` | `symbol_table.hpp`、`symbol_table.cpp` | 维护作用域栈，为声明编号并查找可见符号 |
| `semantic` | `analyzer.hpp`、`analyzer.cpp` | 在 AST 上绑定名称，检查循环控制语句和函数末尾的返回语句 |
| `ir` | `ir.hpp`、`generator.hpp`、`generator.cpp` | 定义四元式，管理临时变量和标签，从已绑定的 AST 生成指令序列 |
| `ir` | `statement.cpp`、`expression.cpp` | 分别生成语句控制流、表达式求值与短路跳转指令 |
| `ir` | `printer.hpp`、`printer.cpp` | 将四元式格式化为可读的三地址码 |

## 命令行接口

运行 `./build/gibc --help` 查看参数。当前省略 `--tokens` 也会执行词法分析。每行输出一个 Token 的原文、类型编号和从 1 开始的行列号，省略末尾的 EOF。词法错误写入标准错误流，包含文件名、原因和位置，退出码非零。

| 命令 | 输出 | 状态 |
| --- | --- | --- |
| `./build/gibc --tokens examples/sum.c` | 带行列号的 Token 列表 | 已实现 |
| `./build/gibc --ast examples/sum.c` | 缩进展示的语法树 | 计划中 |
| `./build/gibc --check examples/sum.c` | 语义检查结果 | 计划中 |
| `./build/gibc --ir examples/sum.c` | 三地址码 | 计划作为首版默认模式 |

每个模式运行到指定阶段为止。错误写入标准错误流，给出文件、行列、阶段和原因，返回非零状态，停止后续阶段。

## C 语言子集

详见[词法规则、EBNF 文法与语义约定](docs/grammar.md)。

| 类别 | 计划支持 |
| --- | --- |
| 程序 | 仅一个 `int main()`，函数体末尾显式写 `return 表达式;` |
| 词法 | 标识符、十进制整数、关键字、运算符、分隔符、空白、行注释和块注释 |
| 声明 | 块内或 `for` 初始化处的 `int x;` 或 `int x = 表达式;`，每条声明一个变量 |
| 语句 | 单独赋值语句、块、`if/else`、`while`、`for`、`break`、`continue`、`return`，允许嵌套，`else` 匹配最近的未配对 `if` |
| 表达式 | 从高到低为括号和基本项、一元正负号与 `!`、`* / %`、`+ -`、`< <= > >=`、`== !=`、`&&`、`\|\|` |
| 语义 | 块作用域，同层重名报错，内层允许遮蔽，引用和赋值前检查声明。整数零为假，非零为真，逻辑与比较结果为 0 或 1 |

第一版不支持预处理、输入输出库、全局变量、自定义函数、数组、指针、浮点、字符串、递增递减或复合赋值。不做优化和未初始化读取分析。

## 编译流程

1. **词法分析**　手写扫描器，记录每个 Token 的种类、原文和起始行列。优先匹配双字符运算符，区分注释和除法。
2. **语法分析**　使用递归下降解析器构建抽象语法树（AST），保留源码位置。按优先级分层解析表达式，同级二元运算符按左结合处理。
3. **语义分析**　用作用域栈管理符号表，为每个声明分配唯一编号，将变量引用绑定到可见范围内最近的声明。
4. **中间代码生成**　遍历完成名称绑定的 AST，生成四元式 `(op, arg1, arg2, result)`。独立的打印器将指令序列格式化为三地址码。

逻辑运算采用短路求值。`a && b` 仅在 `a` 为真时计算 `b`，`a || b` 仅在 `a` 为假时计算 `b`。当逻辑表达式用于赋值或返回时，生成的代码在真假两个分支中分别写入 `1` 和 `0`，再汇合。

## 输入与预期输出

以下程序计算 1 到 10 之间所有偶数的和，预期返回 `30`。

```c
int main() {
    int i = 1;
    int sum = 0;
    while (i <= 10) {
        if (i % 2 == 0) {
            sum = sum + i;
        }
        i = i + 1;
    }
    return sum;
}
```

预期三地址码示意如下。变量带唯一编号，标签和临时变量由编译器分配。

```text
func main
  i.0 = 1
  sum.1 = 0
L0:
  ifFalse i.0 <= 10 goto L2
  t0 = i.0 % 2
  ifFalse t0 == 0 goto L1
  t1 = sum.1 + i.0
  sum.1 = t1
L1:
  t2 = i.0 + 1
  i.0 = t2
  goto L0
L2:
  return sum.1
end
```

## 首版测试计划

- **阶段输出**　比较示例程序的 Token、AST 和三地址码与预期结果，确保编号稳定且每个跳转目标恰好定义一次。
- **表达式与控制流**　覆盖运算优先级、左结合、变量遮蔽、嵌套分支、零次循环、多层循环及 `break` 和 `continue` 的跳转目标。用 `0 && (1 / 0)` 和 `1 || (1 / 0)` 检查短路求值。
- **结果对照**　用独立测试脚本解释执行三地址码，设置执行步数上限。将结果与系统 C 编译器编译运行同一程序的退出码比较。对照用例须避免未定义行为，并将返回值限制在 0 到 255。
- **错误诊断**　覆盖非法字符、未闭合注释、缺少分号或右括号、重复声明和未声明变量。检查退出码、错误阶段及源码位置，确保失败时不输出残缺的中间代码。

## 许可证

本项目采用 [Apache License 2.0](LICENSE)。
