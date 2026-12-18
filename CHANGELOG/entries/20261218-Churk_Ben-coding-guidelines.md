# 记录项目编码规范并检查现有代码

在 `AGENTS.md` 记录注释、提交、接口调整、测试和变更记录要求。精简 AST、词法器、源码位置与诊断中的注释。编译器接口和运行行为保持不变，使用者无需迁移。

按仓库的 `.clang-format` 统一 C 示例、解析器与测试的格式，整理构建和运算符匹配的注释。第三方库源码保持原样。

诊断测试检查编译阶段、位置、非空原因和命令行退出行为，帮助测试检查选项名，允许调整英文文案。词法错误用例的 `expected` 从包含原因的数组迁移为含 `offset`、`line`、`column` 的对象。Token 表格和 AST 树形输出仍有专门的格式对照测试。

## 验收

- 逐个对照 12 个修改过的 C++ 文件，去除行注释和空白后与原文件一致。
- 使用 clang-format 19.1.1 执行 `clang-format --dry-run --Werror`，54 个自有 C/C++ 文件全部通过。
- 核对 `tests/lexer_cases.json` 的 41 个错误用例，输入与预期行列保持一致，字节偏移按输入的 UTF-8 编码计算。
- 使用 `g++ -std=c++17 -Iinclude -Wall -Wextra -Wpedantic -fsyntax-only` 分别检查 24 个自有头文件，全部可独立包含。检查项目 Markdown 中的 264 处本地引用，目标均存在。
- 在独立目录用 Ninja 和 GCC 14.2.0 完成 Debug 构建，5 组测试全部通过。
- `cmake --build build --parallel 8` 构建成功，`ctest --test-dir build --output-on-failure` 通过 5 组测试。

贡献者为 Churk_Ben，使用 Codex 协助。关联 PR 待补充。
