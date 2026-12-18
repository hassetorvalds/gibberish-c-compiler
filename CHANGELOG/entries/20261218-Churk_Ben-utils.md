# 整理编译器共享工具

源码位置和诊断归入 `utils`。词法器和解析器用 `fail` 报告当前位置或指定位置的错误。解析器和 Token 流共用 `expected`。命令行的诊断格式保持不变。

## 迁移

- 将 `common/source.hpp` 和 `common/diagnostic.hpp` 的包含路径改为 `utils/source.hpp` 和 `utils/diagnostic.hpp`。类型仍在 `gibc` 命名空间内。
- `Diagnostic::what()` 只提供原因，位置通过 `location` 读取。将 `error.format(path)` 改为 `gibc::formatDiagnostic(error, path)`。`Stage` 仅保留 `Lexer` 与 `Parser`。
- 词法测试的错误用例采用 `[错误原因, 行号, 列号]`。

## 验收

- `cmake --build build --parallel 8` 构建成功。
- `ctest --test-dir build --output-on-failure` 通过 5 组测试。

贡献者为 Churk_Ben，使用 Codex 协助。关联 PR 待补充。
