# 集中语义分析状态与诊断职责

`semantic::analyze(program)` 每次创建独立的内部 `Analyzer`，由其持有符号表，完成入口检查、声明与引用绑定、表达式类型检查和 AST 标注。所有语义诊断统一经过 `Analyzer::fail()`。表达式与块检查直接使用分析器持有的符号表，不再逐层传递。

`SymbolTable` 只负责作用域、符号存储、查找和编号分配，不修改 AST 或生成诊断。`insert(name, declaration, kind, type)` 返回具名的 `SymbolTable::InsertResult`，以 `symbol` 和 `inserted` 表达符号引用及插入状态；同层重名返回已有符号，不覆盖原声明或消耗编号。分析器据此报告重复声明及原声明位置，并只在插入成功后写回声明编号。符号引用和指针在所属作用域退出或符号表销毁后失效。

公开分析入口、M1.1 的支持范围、首错终止行为和成功后的 AST 标注保持不变，CLI 与 IR 消费者无需迁移。直接使用符号表的调用方需将 `declare(ast::Name &, kind, type)` 改为 `insert(name.text, name.range, kind, type)`，自行处理返回状态及 AST 回写；删除旧接口，不保留兼容转发。结果支持 `const auto [symbol, inserted]` 结构化绑定；若使用此前的 `std::pair` 返回类型，需将 `.first`、`.second` 改为 `.symbol`、`.inserted`，显式结果类型改为 `SymbolTable::InsertResult`。仓库内唯一代码消费者使用结构化绑定，开发文档同步说明结果成员及引用生命周期。

## 验收

- `cmake --build build --parallel 6` 成功。
- 将插入结果改为具名结构后，重新构建并编译运行下述 `inspect.cpp`，插入状态、重名与遮蔽行为、诊断位置及重复分析标注均保持一致；格式与差异检查通过。
- 改动前将 17 个示例在 `--tokens`、`--ast`、`--check`、`--ir` 下的结果保存到 `.cache/semantic-analyzer/baseline.json`，改动后用 PowerShell 逐项核对：68 组退出状态及成功输出全部一致，不以错误文案作为断言。
- 用临时程序观察新接口和 AST 标注：`g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude .cache/semantic-analyzer/inspect.cpp build/libgibc_core.a -o .cache/semantic-analyzer/inspect.exe`，随后执行 `.cache/semantic-analyzer/inspect.exe`。首次插入编号为 0，重名返回同一符号并保留原位置与种类，内层遮蔽编号为 1，退出后恢复外层查找，新声明编号为 2。同一进程中重复声明、自引用及类型错误均抛出语义诊断，位置分别为 3:7、2:11、2:11；之后成功分析并再次分析同一 AST，两次声明编号均为 0、1、2，引用均绑定到 1，相关表达式类型均为 `i32`。
- `build/gibc.exe --check .cache/semantic-analyzer/duplicate.gib` 返回 1，人工核对诊断包含当前声明 3:7 与原声明 2:7。
- 将 `build/gibc.exe --ir examples/m1.1.gib` 输出保存为 `.cache/semantic-analyzer/m1.ll`；`llvm-as .cache/semantic-analyzer/m1.ll -o .cache/semantic-analyzer/m1.bc` 和 `opt -passes=verify -disable-output .cache/semantic-analyzer/m1.bc` 通过。执行 `clang --target=x86_64-w64-windows-gnu .cache/semantic-analyzer/m1.ll runtime/panic.c -o .cache/semantic-analyzer/m1.exe` 后运行生成程序，无输出且退出码为 0。
- `clang-format --dry-run --Werror include/semantic/symbol_table.hpp src/semantic/symbol_table.cpp src/semantic/analyzer.cpp` 与 `git diff --check` 通过。验收辅助文件仅放在忽略目录 `.cache/semantic-analyzer/`，不新增仓库测试或测试框架。

贡献者为 Churk_Ben，使用 Codex 协助。关联 PR 待补充。
