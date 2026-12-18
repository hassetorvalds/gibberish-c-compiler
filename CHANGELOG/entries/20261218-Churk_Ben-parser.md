# 整理语法分析模块

每次解析由一个 `Parser` 持有一个 `TokenStream`。语法规则通过流读取 Token、记录源码范围和报告诊断。拆分 `>=` 后，类型范围仍结束在两个字符之间。

顶层项和类型分别在 `item.cpp` 和 `type.cpp` 中解析。`CommaList` 负责读取分隔符和结束符，调用表达式保留实参列表的尾随逗号。空记录仍写作 `|:|`。

二元运算按具名优先级解析。块与字典共用首个表达式的解析结果，区间步长仍归区间所有。独立块、`if` 和 `match` 的分号规则由解析器记录，无需从 AST 反查节点类型。换行本身不结束表达式。

## 兼容性与迁移

解析入口仍为 `gibc::parser::parse(tokens)`，返回的 AST 独立于输入。现有调用方无需迁移。`TokenStream` 增加 `position()` 和 `rangeFrom(start)`，诊断方法可直接调用。

## 验收

- MinGW 下执行 `cmake --build build --parallel 6` 和 `ctest --test-dir build --output-on-failure`，5 组测试全部通过。
- MSVC 增量链接时出现链接器内部错误 LNK1000。执行 `cmake --build out/build/x64-debug --clean-first --parallel 6` 和 `ctest --test-dir out/build/x64-debug --output-on-failure`，重新构建成功，5 组测试全部通过。
- 用 MinGW 构建的 `gibc --ast` 对照重构前后的 510 份输入，包括补齐上下文后的 69 个语言指南示例、二元和区间运算组合、接收者、列表分隔符、模式、块与字典、分号省略。375 份解析成功，135 份报错，退出码、标准输出和标准错误均一致。

贡献者为 Churk_Ben，使用 Codex 协助。关联 PR 待补充。
