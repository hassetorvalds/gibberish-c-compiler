# Gibberish C Compiler (GibCC)

GibCC 是用 C++17 编写的教学编译器，命令行程序名为 `gibc`。
新版设计采用静态类型、共享引用和模式匹配，编译目标是可读的三地址码。

**当前进度**　新版语言规范已合入主分支。现有程序只能对[旧版 C 子集](docs/legacy/c-subset.md)做词法分析。

## 构建与测试

需要 CMake 3.16+、支持 C++17 的编译器和构建工具。以下命令在仓库根目录执行，适用于 Ninja 等单配置生成器。

```sh
cmake -S . -B build
cmake --build build
./build/gibc --tokens examples/sum.c
cd build
ctest --output-on-failure
```

`--tokens` 是默认模式。输出包含每个 Token 的原文、类型编号和起始行列，可与[示例输出](tests/sum.tokens)对照。

## 文档

| 文档 | 内容 |
| --- | --- |
| [首版实现范围（提案）](docs/mvp.md) | 最小功能、验收程序和回归测试 |
| [语言指南](docs/language.md) | 从一个求和程序了解类型、绑定、控制流与模式匹配 |
| [EBNF 文法](docs/grammar.md) | 词法规则、产生式、解析歧义与语义约束 |
| [IR 指令集](docs/ir.md) | 值、栈槽、基本块与指令表 |
| [从 AST 到 IR](docs/lowering.md) | 表达式、循环与模式的翻译规则及完整求和示例 |
| [开发指南](docs/development.md) | 代码结构、测试、实现顺序与待定设计 |

本项目采用 [Apache License 2.0](LICENSE)。
