# 实现 M1.1 的名称绑定与类型检查

`semantic::analyze(program)` 检查单个无参数、返回 `()` 的 `main`，按声明顺序绑定单名 `let`，检查 `i32` 字面量、变量引用和二元加减乘。支持显式 `i32` 标注。初始化式看不到正在声明的名字，同层重名会同时报告原声明位置。越界字面量在分析时报错，运算溢出留给运行时。

分析成功后，函数名、绑定名和变量引用携带符号编号，表达式携带推断类型。新增 `Stage::Semantic` 和 `Expr::inferredType`，解析接口及 AST 文本格式保持不变。使用核心库的调用方需重新编译，处理诊断阶段的代码应覆盖新增枚举项。

新增 `--check` 和 `driver::Output::Check`，与默认的 Token 模式及 AST 模式互斥。检查成功时静默退出，失败时向标准错误流报告首个诊断并返回 1。尚未支持的语法结构仅在语义检查时受限，既有命令无需迁移。

## 验收

- `cmake -S . -B build-semantic -DCMAKE_CXX_COMPILER=/usr/bin/g++` 和 `cmake --build build-semantic -j6` 成功。
- 用临时 C++ 程序链接 `libgibc_core.a`，执行 `build-semantic/verify` 通过。核对 M1.1 中三个声明的编号互异、引用与声明一致、两棵初始化表达式树的类型均为 `i32`，重复分析编号稳定。另核对符号表的遮蔽、出栈恢复与编号不复用，以及自引用的诊断阶段和行列。
- `./build/gibc --check examples/m1.1.gib` 无输出，退出码为 0。其余 16 个示例在 `--check` 下均因超出支持范围被拒绝。
- 用临时脚本对 17 个示例分别执行默认模式、`--tokens` 和 `--ast`，51 次退出码与输出均与改动前一致。另核对 5 个合法输入、25 个非法或尚未支持的输入以及 4 种互斥参数组合，结果符合预期。
- `git diff --check` 和变更文件的 `clang-format --dry-run --Werror` 检查通过。

贡献者为 hassetorvalds，使用 Codex 协助。关联 PR 待补充。
