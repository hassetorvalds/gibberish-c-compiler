# 整理词法分析模块

词法分析和 Token 打印统一使用 `gibc::lexer`。逐个读取与批量扫描均保留实际 Token 的原文和源码范围。输入结束由 `nextToken()` 的空可选值或批量结果的序列长度表示。

`Lexer` 持有一个 `Cursor`，所有扫描规则都是 `Lexer` 的成员函数。游标持有源码并负责 UTF-8、换行、位置更新与切片。单点号后的数字按元组位置扫描，忽略中间的空白和行注释。

Token 信息表分别记录枚举值、显示名和固定拼写。编译时检查漏项、重复类型和重复拼写。`TokenType::Count` 仅标记枚举上界。固定拼写按首字节分组。标识符整词匹配，符号从候选项中选取最长前缀，长度由拼写决定。

## 迁移

- 将 `gibc` 下的 `Lexer`、`Token`、`TokenType`、`tokenTypeName` 和 `fixedTokenType` 改用 `gibc::lexer` 限定。
- `TokenType` 枚举项使用大驼峰命名，例如 `KW_LET` 改为 `KwLet`，`LPAREN` 改为 `LeftParen`。解析器、测试和开发指南示例已同步更新。命令行用法、Token 表格及诊断中的类型名保持不变。
- EOF Token 的移除、逐个读取接口变化及验收记录见[语法分析条目](20261218-Churk_Ben-parser.md)。

## 验收

以下为此前词法分析整理时的验收记录，当时仍包含 EOF Token 和测试套件。

- MinGW 下执行 `cmake --build build --parallel 6` 和 `ctest --test-dir build --output-on-failure`，5 组测试全部通过。
- MSVC 开发环境下执行 `cmake --build out/build/x64-debug --parallel 6` 和 `ctest --test-dir out/build/x64-debug --output-on-failure`，5 组测试全部通过。
- 对照重构前后的 `gibc --tokens` 和 `gibc --ast`。112 份输入包含现有词法用例、求和示例、元组索引、换行、转义和非法 UTF-8，224 次对照的退出码、标准输出和标准错误均一致。
- 在临时副本中反转 75 条 Token 记录，重新编译并运行 `lexer_test tests/lexer_cases.json`，全部通过。分别引入遗漏、重复类型和重复拼写，均触发编译期断言。
- 在临时副本中把区间符号 `..=` 换成 `...=`，验证四字符最长匹配、后续源码位置、逐个读取后继续批量扫描，以及跨注释的元组索引切分。开发指南中的前端示例通过 `c++ -std=c++17 -Iinclude -fsyntax-only` 检查。

贡献者为 Churk_Ben，使用 Codex 协助。关联 PR 待补充。
