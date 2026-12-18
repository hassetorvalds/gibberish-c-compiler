# 生成 M1.1 的 LLVM IR

`gibc --ir` 通过语义检查后生成 Windows x86-64 MinGW 目标的 LLVM IR 模块。语言入口返回 `void`，平台入口调用语言入口后返回 0。局部变量按符号编号分配入口栈槽，按源码顺序初始化。整数加减乘使用 LLVM 带溢出检查的内建函数，溢出时跳转到共享错误块调用 `gib_panic(1)`。编译失败时不输出部分模块。

新增 `driver::Output::Ir`，与其他模式互斥。仍默认输出 Token，已有命令无需迁移。核心库的 `ir::generate(program, out)` 只接受语义分析通过的 AST。构建 GibCC 无需 LLVM 库。

新增 C11 运行时源码 `runtime/panic.c`，安装到 `share/gibc/runtime/`。链接时由目标平台的 C 编译器编译该文件。整数溢出向标准错误流报告错误并以失败状态退出。手写的循环示例复用同一个错误处理函数。

## 验收

- `CCACHE_DISABLE=1 cmake --build build -j6` 成功。用临时脚本核对 17 个示例在默认模式、`--tokens`、`--ast` 和 `--check` 下的退出码和输出，68 次与改动前一致。另验收 6 种参数冲突，16 个超出支持范围的示例和 6 个错误输入在 `--ir` 下均失败且标准输出为空。
- `./build/gibc --ir examples/m1.1.gib > m1.ll` 成功。使用 LLVM 22.1.8 执行 `llvm-as m1.ll -o m1.bc`、`opt -passes=verify -disable-output m1.bc`、`opt -S -passes=mem2reg,verify m1.bc -o m1.opt.ll` 均通过，提升后局部栈槽消除。`llc -filetype=obj m1.bc -o m1.obj` 生成 Windows x86-64 COFF 目标文件。未复验 19.1.x 基线。
- 用 Clang 22.1.8 在 x86-64 Linux 上覆盖模块目标，执行 `clang -O0 m1.ll runtime/panic.c -o m1` 和 `clang -O2 m1.opt.ll runtime/panic.c -o m1-opt`。原程序均静默返回 0。另在临时模块每次写槽后采集整数值，两种优化级别均得到 14、24。空函数、单元尾表达式、边界值、嵌套运算及加减乘溢出均符合预期。共校验并执行 11 份模块，优化前后结果一致。文档的手写循环示例链接同一运行时后，两种优化级别均输出 10。
- `clang --target=x86_64-w64-windows-gnu -O0 m1.ll runtime/panic.c -o m1.exe` 缺少 MinGW 目标头文件 `stdio.h`，未完成 Windows 链接与执行。
- 使用 Clang++ 独立构建 Release，`cmake --install .cache/ir-verify/clang-build --prefix .cache/ir-verify/install` 后以安装的编译器和运行时源码重新生成、链接并运行 M1.1，退出码为 0。`git diff --check` 与变更文件的 `clang-format --dry-run --Werror` 通过。

贡献者为 hassetorvalds，使用 Codex 协助。关联 PR 待补充。
