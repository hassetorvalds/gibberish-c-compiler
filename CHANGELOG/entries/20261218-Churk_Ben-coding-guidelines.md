# 记录项目编码规范并检查现有代码

在 `AGENTS.md` 记录注释、提交、接口调整、测试和变更记录要求。精简 AST、词法器、源码位置与诊断中的注释。编译器接口和运行行为保持不变，使用者无需迁移。

按仓库的 `.clang-format` 统一 C 示例、解析器与测试的格式，整理构建和运算符匹配的注释。第三方库源码保持原样。

## 验收

- 逐个对照 12 个修改过的 C++ 文件，去除行注释和空白后与原文件一致。
- 使用 clang-format 19.1.1 执行 `clang-format --dry-run --Werror`，54 个自有 C/C++ 文件全部通过。
- `cmake --build build --parallel 8` 构建成功，`ctest --test-dir build --output-on-failure` 通过 5 组测试。

贡献者为 Churk_Ben，使用 Codex 协助。关联 PR 待补充。
