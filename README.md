# GibCC · Gibberish 编译器

<div width="100%" align="center">
  <img src="public/banner.png" width="100%" alt="GibCC Banner" />
</div>

[Gibberish](docs/language.md) 是一门静态类型语言，支持共享引用和模式匹配。源文件使用 `.gib` 扩展名。

GibCC 是用 C++17 编写的 Gibberish 教学编译器，命令行程序名为 `gibc`，计划生成 LLVM IR，并通过 LLVM 工具链和运行时生成可执行程序。

**当前进度**　已实现[词法和语法分析](docs/grammar.md)，可以打印 Token 表格和[抽象语法树](docs/development.md#ast-打印)。语义检查、LLVM IR 生成和运行时尚未实现。

## 构建与运行

需要 CMake 3.16+、支持 C++17 的编译器和构建工具。以下命令在仓库根目录执行，适用于 Ninja 等单配置生成器。

```sh
cmake -S . -B build
cmake --build build
./build/gibc --tokens examples/m1.1.gib
./build/gibc --ast examples/m1.1.gib
```

`--tokens` 是默认模式。表格从左到右展示起始行号、列号、[类型名](include/lexer/token.hpp)和原文。以下是[算术示例](examples/m1.1.gib)输出的前几行。

```text
Line  Col  Type             Lexeme
----  ---  ---------------  ------
   3    1  KW_FN            fn
   3    4  IDENTIFIER       main
   3    8  LPAREN           (
   3    9  RPAREN           )
```

`--ast` 按源码顺序打印[抽象语法树](docs/development.md#ast-打印)，每层缩进两个空格。`--tokens` 和 `--ast` 互斥。遇到词法或语法错误时，编译器会报告文件名、行列号和原因，并以非零状态退出。

## 文档

| 文档                                   | 内容                                           |
| -------------------------------------- | ---------------------------------------------- |
| [首版实现范围提案](docs/mvp.md)        | 功能里程碑、验收程序和验收方法                 |
| [Gibberish 语言指南](docs/language.md) | 从一个求和程序了解类型、绑定、控制流与模式匹配 |
| [EBNF 文法](docs/grammar.md)           | 词法规则、产生式、解析歧义与语义约束           |
| [IR 指令集](docs/ir.md)                | 值、栈槽、基本块与指令表                       |
| [从 AST 到 IR](docs/lowering.md)       | 表达式、循环与模式的翻译规则及完整求和示例     |
| [GibCC 开发指南](docs/development.md)  | 代码结构、构建、实现顺序与待定设计             |

本项目采用 [Apache License 2.0](LICENSE)。
