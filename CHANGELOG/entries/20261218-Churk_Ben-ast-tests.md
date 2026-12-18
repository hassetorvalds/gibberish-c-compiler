# 解除负数模式测试对默认源码范围的依赖

删除 `NegativePattern` 的两条单参数构造断言。它们把数值类型限制和能否省略源码范围混在了一起。解析器显式传入包含负号的范围，现有 AST 测试继续检查负数模式与数字字面量各自的范围。

AST 和词法器接口、解析行为及命令行输出均未改变，无需迁移。

## 验收

- 在临时头文件中取消 `NegativePattern` 的默认范围，用 `c++ -std=c++17 -fsyntax-only -I<临时目录> -Iinclude` 检查解析器、AST 打印器和相关测试。删除断言前仅 AST 测试的浮点数单参数构造断言失败，删除后该测试通过编译检查。
- MinGW 下执行 `cmake --build build --parallel 6` 和 `ctest --test-dir build --output-on-failure`，5 组测试全部通过。
- MSVC 下执行 `cmake --build out/build/x64-debug --parallel 6` 和 `ctest --test-dir out/build/x64-debug --output-on-failure`，5 组测试全部通过。

贡献者为 Churk_Ben，使用 Codex 协助。关联 PR 待补充。
