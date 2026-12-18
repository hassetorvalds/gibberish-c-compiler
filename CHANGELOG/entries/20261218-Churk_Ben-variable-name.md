# 统一变量引用的名称表示

`VariableExpr` 接收并保存完整的 `Name`，由其承载名字、标识符范围与绑定编号。解析器直接移动已经解析的名称，字段简写复制名称构造变量引用。语义分析、AST 打印器和 IR 生成同步读取该成员，不再单独维护变量引用的符号编号。

表达式范围和标识符范围各自保留：例如 `((x))` 的表达式范围包含括号，`name.range` 只覆盖 `x`。现有语义诊断仍使用表达式范围。语言支持范围、CLI 输出和生成的 LLVM IR 保持不变。

直接构造 AST 的调用方需将 `VariableExpr(text, range)` 改为 `VariableExpr(Name{text, range})`；成员访问从 `.name` 和 `.symbol` 分别改为 `.name.text` 和 `.name.symbol`。旧构造函数和字段不保留兼容层，调用方需重新编译。开发文档已同步。

## 验收

- `cmake --build build --parallel 6` 成功。
- `& ./.cache/ast-name/compare.ps1` 对照修改前保存的 17 个示例、四种输出模式，68 组退出状态和成功输出一致；不按错误文案断言。
- `g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude .cache/semantic-analyzer/inspect.cpp build/libgibc_core.a -o .cache/ast-name/inspect.exe` 成功，运行 `.cache/ast-name/inspect.exe` 核对两次分析的声明编号为 0、1、2，变量引用均绑定到 1，相关表达式类型均为 `i32`。`((x))` 的表达式范围为列 32 至 37，名称范围为列 34 至 35，重复分析保持一致。重名、自引用与类型错误的阶段和位置保持原验收结果。
- `clang-format --dry-run --Werror include/ast/expression.hpp src/parser/parser_expression.cpp src/semantic/analyzer.cpp src/ast/printer.cpp src/ir/expression.cpp` 和 `git diff --check` 通过。辅助文件仅保存在忽略目录 `.cache/`，不新增测试套件。

贡献者为 Churk_Ben，使用 Codex 协助。关联 PR 待补充。
