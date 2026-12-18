# 整理语法分析模块

每次解析由一个 `Parser` 持有一个 `TokenStream`。语法规则通过流读取 Token、记录源码范围和报告诊断。拆分 `>=` 后，类型范围仍结束在两个字符之间。

顶层项和类型分别在 `item.cpp` 和 `type.cpp` 中解析。`CommaList` 负责读取分隔符和结束符，调用表达式保留实参列表的尾随逗号。空记录仍写作 `|:|`。

## 兼容性与迁移

解析入口仍为 `gibc::parser::parse(tokens)`，返回的 AST 独立于输入。现有调用方无需迁移。`TokenStream` 增加 `position()` 和 `rangeFrom(start)`，诊断方法可直接调用。

## 验收

- MinGW 下执行 `cmake --build build --parallel 6` 和 `ctest --test-dir build --output-on-failure`，5 组测试全部通过。

贡献者为 Churk_Ben，使用 Codex 协助。关联 PR 待补充。
