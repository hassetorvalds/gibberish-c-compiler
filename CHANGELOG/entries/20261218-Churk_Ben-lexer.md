# 整理词法分析模块

词法分析和 Token 打印统一使用 `gibc::lexer`。逐个读取与批量扫描均保留 Token 原文、源码范围和末尾 EOF。

内部游标统一处理 UTF-8、换行和位置更新。空白、注释、标识符与符号在扫描入口处处理，数字和带引号的字面量各自独立扫描。

## 迁移

将 `gibc` 下的 `Lexer`、`Token`、`TokenType`、`tokenTypeName` 和 `fixedTokenType` 改用 `gibc::lexer` 限定。头文件路径和命令行用法保持不变。解析器、测试和开发指南示例已同步更新。

## 验收

- `cmake --build build --parallel 6` 构建成功。
- `ctest --test-dir build --output-on-failure` 通过词法、命令行、前端、AST 和解析器共 5 组测试。

贡献者为 Churk_Ben，使用 Codex 协助。关联 PR 待补充。
