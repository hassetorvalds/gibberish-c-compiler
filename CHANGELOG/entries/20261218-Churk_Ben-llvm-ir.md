# 调整为直接生成 LLVM IR

将编译路线确定为 AST、语义分析、LLVM IR、LLVM 优化与机器码生成、链接运行时。初期直接输出 `.ll`，通过外部工具处理，不引入 LLVM 库依赖，也不实现自定义 IR 解释器。初始验证基线为 LLVM/Clang 19.1.x，目标为 Windows x86-64 MinGW。

重写 IR 生成约定和翻译规则，明确实际类型、`ptr`、入口栈槽、基本块终结、`mem2reg`、溢出检查、运行时边界与平台入口包装。保留语言已有的求值顺序、短路、共享对象、字典顺序、循环清理与模式匹配行为。补充可独立校验、链接执行的整数累加 LLVM 模块和最小 C 运行时示例。

删除尚未实现、也未被构建使用的 `Opcode`、`Operand`、`Quad`、`Program` 和独立 IR 打印器声明；生成入口改为 `void generate(const ast::Program &, std::ostream &)`，表达式与语句的占位说明同步到 LLVM。下游若引用这些预留接口，需要改用文本生成入口；仓库中没有实际消费者。文档、P0 提案及经用户确认的 README 简介和进度同步更新，历史 C 子集文档保留原设计。

本次只调整设计和占位接口，未实现语义分析、`--ir` 或完整运行时，当前 CLI 行为与构建依赖不变。示例的两个 C 函数仅用于验证文档，不代表完整语言运行时已经完成。

## 验收

- `cmake --build build --parallel 6` 成功；IR 占位文件仍不加入构建。
- `clang++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -fsyntax-only src/ir/generator.cpp src/ir/expression.cpp src/ir/statement.cpp` 通过。
- 从 `docs/lowering.md` 提取代码块到 `.cache/llvm-ir-verify/`；Gibberish 源码通过 `build/gibc.exe --ast .cache/llvm-ir-verify/program.gib`。无新增测试文件或测试框架。
- 使用本机 LLVM/Clang 19.1.1，按 `docs/ir.md` 的命令执行 `llvm-as`、`opt -passes=verify -disable-output`、`opt -S -passes=mem2reg,verify`，完整模块及独立的 `choose` 分支函数均通过校验。
- 使用 `clang --target=x86_64-w64-windows-gnu -O0 program.ll runtime.c -o program.exe` 及优化后的模块与 `-O2` 链接运行，两者均输出数值 `10`、退出码为 `0`。
- 将完整模块的入口调用参数改为 `0`、`-1`、`65535`、`65536`，分别以 `-O0` 和 `-O2` 编译。前三者结果分别为 `0`、`0`、`2147450880`，退出码均为 `0`；最后一项整数溢出，无正常数值输出，退出码为 `1`。核对数值与退出状态，不依赖诊断文案。
- `llc -filetype=obj program.bc -o program.obj` 后交给同目标 Clang 链接 `runtime.c`，程序输出 `10`、退出码为 `0`。
- `git diff --check` 通过。

贡献者为 Churk_Ben，使用 Codex 协助。关联 PR 待补充。
