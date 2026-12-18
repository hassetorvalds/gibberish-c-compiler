# 整理语法分析模块

`parser.hpp` 集中定义 `Parser` 及其私有类型。`parser.cpp` 提供入口和公共规则，`parser_*.cpp` 按职责拆分实现，`parser_expression_primary.cpp` 负责基本表达式。

每次解析使用一个私有的 `TokenStream`。语法规则通过流读取 Token、记录源码范围和报告诊断。拆分 `>=` 只需一个可复用的赋值号，类型范围仍结束在两个字符之间。

`CommaList` 负责读取分隔符和结束符，调用表达式保留实参列表的尾随逗号。空记录仍写作 `|:|`。

二元运算按具名优先级解析。块与字典共用首个表达式的解析结果，区间步长仍归区间所有。独立块、`if` 和 `match` 的分号规则由解析器记录，无需从 AST 反查节点类型。换行本身不结束表达式。

## 兼容性与迁移

解析入口仍为 `gibc::parser::parse(tokens)`，返回的 AST 独立于输入。直接使用 `gibc::parser::TokenStream` 的代码需改为包含 `parser/parser.hpp` 并调用 `parse(tokens)`。原有的独立 Token 流接口已移除。前端测试通过解析入口检查诊断位置和 EOF 约束，解析器测试从 AST 和原始 Token 验证类型结束符的拆分。

## 验收

- MinGW 下执行 `cmake --build build --parallel 6` 和 `ctest --test-dir build --output-on-failure`，5 组测试全部通过。
- MSVC 增量链接时出现链接器内部错误 LNK1000。执行 `cmake --build out/build/x64-debug --clean-first --parallel 6` 和 `ctest --test-dir out/build/x64-debug --output-on-failure`，重新构建成功，5 组测试全部通过。
- 用 MinGW 构建的 `gibc --ast` 对照重构前后的 512 份输入，包括补齐上下文后的 69 个语言指南示例、二元和区间运算组合、接收者、列表分隔符、模式、块与字典、分号省略、连续多次拆分类型结束符。376 份解析成功，136 份报错，退出码、标准输出和标准错误均一致。
- 提取开发指南的前端示例，执行 `c++ -std=c++17 -Iinclude -fsyntax-only -x c++ -`，编译检查通过。

贡献者为 Churk_Ben，使用 Codex 协助。关联 PR 待补充。
