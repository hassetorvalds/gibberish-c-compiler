# 让函数生成入口接收完整函数

内部 `FunctionEmitter::emit(function, out)` 接收完整的 `ast::FnItem`，直接读取函数名称和函数体。调用方不再拆开传入 LLVM 名称与块。函数定义与平台入口包装器共用内部 `functionName()`，统一按声明编号生成 `@gib.fn.<id>`，不重复维护符号拼接规则。

公开的 `ir::generate(program, out)`、M1.1 支持范围、生成的 LLVM IR 和运行时行为保持不变。旧的内部 `emit(name, block, out)` 签名移除，不保留兼容转发；引用内部头文件的调用方需传入已通过语义分析的完整函数。开发文档同步说明入口与命名职责。

## 验收

- `cmake --build build --parallel 6` 成功。
- `& ./.cache/ast-name/compare.ps1` 对照本轮两项优化之前保存的基线，17 个示例在四种输出模式下的 68 组退出状态与成功输出一致。
- `& ./.cache/ir-function/verify.ps1` 对 M1.1 示例、空函数、显式单元返回及带括号变量引用、整数加法溢出四种输入生成 IR。依次执行 `llvm-as`、`opt -passes=verify -disable-output` 和 `opt -S '-passes=mem2reg,verify'`，全部通过。
- 上述脚本以 `clang --target=x86_64-w64-windows-gnu` 将原始及优化后的四份模块分别链接 `runtime/panic.c` 并执行。八次运行均无标准输出；正常输入退出码均为 0，整数溢出退出码均为 1，不依赖诊断文案断言。
- `clang-format --dry-run --Werror src/ir/generator_impl.hpp src/ir/generator.cpp` 和 `git diff --check` 通过。验收辅助文件仅保存在忽略目录 `.cache/`，不新增测试套件。

贡献者为 Churk_Ben，使用 Codex 协助。关联 PR 待补充。
