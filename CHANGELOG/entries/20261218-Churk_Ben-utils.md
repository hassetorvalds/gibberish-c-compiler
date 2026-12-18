# 整理编译器共享工具

源码位置和诊断归入 `utils`。词法器和解析器用 `fail` 报告当前位置或指定位置的错误。解析器和 Token 流共用 `expected`。命令行的诊断格式保持不变。

词法器和解析器共用 `utils/utf8.hpp` 与 `utils/escape.hpp` 提供的 UTF-8 解码、标量校验和转义处理。Token 打印器与 AST 打印器通过 `writeEscaped` 分别显示源码原文和解码后的字符串，保留各自的输出格式。

## 迁移

- 将 `common/source.hpp` 和 `common/diagnostic.hpp` 的包含路径改为 `utils/source.hpp` 和 `utils/diagnostic.hpp`。类型仍在 `gibc` 命名空间内。
- `Diagnostic::what()` 只提供原因，位置通过 `location` 读取。将 `error.format(path)` 改为 `gibc::formatDiagnostic(error, path)`。`Stage` 仅保留 `Lexer` 与 `Parser`。
- 词法测试的错误用例使用 `offset`、`line` 和 `column` 记录预期位置，详见[编码规范检查记录](20261218-Churk_Ben-coding-guidelines.md)。

## 验收

- `cmake --build build --parallel 8` 构建成功。
- `ctest --test-dir build --output-on-failure` 通过 5 组测试。
- 对照提取文本处理函数前后的 `gibc --tokens` 和 `gibc --ast`。116 份输入覆盖词法用例、Unicode 边界、控制字符、非法 UTF-8 与不完整转义，232 次对照的退出码、标准输出和标准错误均一致。

贡献者为 Churk_Ben，使用 Codex 协助。关联 PR 待补充。
