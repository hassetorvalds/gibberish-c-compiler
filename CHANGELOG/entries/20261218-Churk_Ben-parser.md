# 整理语法分析模块

公共头文件 `include/parser/parser.hpp` 只声明 `parse(tokens)`。`src/parser/parser_impl.hpp` 平铺声明内部的 `TokenStream`、`CommaList` 和 `Parser`，构造函数和成员函数的实现放在 `.cpp` 中。`Parser` 按入口、辅助类型、语法规则和状态字段组织声明，通过内部可访问的构造函数与 `program()` 提供解析能力，无需将入口函数声明为友元。

解析器由七个源文件实现。`parser.cpp` 提供入口、Token 操作和公共规则；`parser_statement.cpp` 集中处理块、关键字语句、赋值、表达式语句和尾表达式，并负责块与字典的消歧；`parser_expression.cpp` 按优先级、一元、后缀和基本表达式组织解析流程。顶层项、类型、模式和字面量各自保留独立实现文件。

每个 `Parser` 私有持有一个 `TokenStream`。语法规则通过流读取 Token、记录源码范围和报告诊断。拆分 `>=` 只需一个可复用的赋值号，类型范围仍结束在两个字符之间。

Token 序列只保存实际 Token，解析器按索引与序列长度判断是否结束。空序列表示空程序；输入无需额外结束标记，入口不再遍历列表校验 EOF。

`CommaList` 负责读取分隔符和结束符，调用表达式保留实参列表的尾随逗号。空记录仍写作 `|:|`。

二元运算按具名优先级解析。块与字典共用首个表达式的解析结果，区间步长仍归区间所有。独立块、`if` 和 `match` 的分号规则由解析器记录，无需从 AST 反查节点类型。换行本身不结束表达式。

## 兼容性与迁移

解析入口仍为 `gibc::parser::parse(tokens)`，返回的 AST 独立于输入。直接使用 `gibc::parser::TokenStream` 的代码需改为包含 `parser/parser.hpp` 并调用 `parse(tokens)`。原有的独立 Token 流接口已移除，`Parser` 类定义也不再由公共头文件提供。调用方无需包含内部头文件。

源文件合并只调整代码位置和包含关系，保留现有文法、AST 和诊断行为。自行枚举解析器源文件的构建配置需移除 `parser_block.cpp`、`parser_expression_primary.cpp` 和 `parser_token_stream.cpp`，其实现分别归入语句、表达式和入口文件。

移除结束 Token 后，`TokenType::EndOfFile` 不再存在。`Lexer::nextToken()` 改为返回 `std::optional<Token>`，输入耗尽时返回 `std::nullopt`；`tokenize()` 不再追加 EOF。逐个读取的调用方需改为检查可选值，手工构造 Token 列表的调用方只需提供实际 Token。`parse(tokens)` 的签名保持不变，不再抛出 EOF 约束相关的 `std::invalid_argument`。

输入耗尽时，语法诊断显示 `end of input`，位置取最后一个实际 Token 的末尾，忽略尾随空白和注释。程序源码范围同样结束于最后一个 Token。空序列使用偏移 0、行列 1:1，程序范围为空。正常 Token 的位置、Token 表格和非空程序的 AST 结构不变。

## 验收

以下为此前语法分析整理时的验收记录；当时使用的测试套件已由后续独立变更移除。

- MinGW 下执行 `cmake --build build --parallel 6` 和 `ctest --test-dir build --output-on-failure`，5 组测试全部通过。
- MSVC 增量链接时出现链接器内部错误 LNK1000。执行 `cmake --build out/build/x64-debug --clean-first --parallel 6` 和 `ctest --test-dir out/build/x64-debug --output-on-failure`，重新构建成功，5 组测试全部通过。
- 用 MinGW 构建的 `gibc --ast` 对照重构前后的 512 份输入，包括补齐上下文后的 69 个语言指南示例、二元和区间运算组合、接收者、列表分隔符、模式、块与字典、分号省略、连续多次拆分类型结束符。376 份解析成功，136 份报错，退出码、标准输出和标准错误均一致。
- 提取开发指南的前端示例，执行 `c++ -std=c++17 -Iinclude -fsyntax-only -x c++ -`，编译检查通过。

本次源文件收拢与接口隔离的验收：

- 执行 `cmake --build build --parallel 6`；初始化 Visual Studio 开发环境后执行 `cmake --build out/build/x64-debug --parallel 6`，MinGW 和 MSVC 均构建成功。
- 与调整前的 Git 版本逐项比较，56 个函数定义和完整的 `Parser` 类定义保持原样；解析器源文件从 10 个减少为 7 个。
- 对 25 份临时输入分别运行调整前的 `gibc --ast`、当前 MinGW 和 MSVC 构建，19 份解析成功、6 份报错。输入涵盖示例程序、运算与后缀、块和字典、分号、控制流、类型结束符拆分、模式及字面量。AST 输出、退出码、诊断阶段和位置均一致，未新增测试套件或固定诊断文本断言。
- 提取开发指南的两个 C++ 示例，执行 `c++ -std=c++17 -Iinclude -fsyntax-only -x c++ -`，均通过；对公开头文件、内部头文件和合并后的实现执行 `clang-format --dry-run --Werror`，通过。
- 使用 `ninja -C build -t deps` 检查 `main.cpp.obj` 和 `parser_expression.cpp.obj`：调用方只依赖公开的 `parser.hpp`，解析器实现同时依赖 `parser_impl.hpp`。开发文档中的文件链接和 CMake 源文件列表已同步。
- EOF 校验改为普通循环后，重新执行上述 MinGW 和 MSVC 构建命令，以及 `clang-format --dry-run --Werror src/parser/parser.cpp`，均通过；`build/gibc.exe --ast examples/sum.gib` 成功解析示例。

移除 EOF Token 的验收：

- 执行 `cmake --build build --parallel 6` 和 Visual Studio 开发环境下的 `cmake --build out/build/x64-debug --parallel 6`，均成功；变更的 C++ 文件通过 `clang-format --dry-run --Werror`。
- 使用 `c++ -std=c++17 -Iinclude .cache/parser-eof-review/check.cpp build/libgibc_core.a -o .cache/parser-eof-review/check.exe` 编译临时接口检查程序并运行，通过空序列、仅注释输入、重复读取结束状态、逐个读取后继续批量扫描、程序源码范围、`>=` 拆分及缺少表达式时的诊断位置检查。检查依据为 Token、AST 和诊断字段，未断言诊断文本，未新增仓库测试套件。
- 对 36 份临时输入分别运行调整前后构建的 `--tokens` 和 `--ast`。20 份解析成功、16 份报错；MinGW 和 MSVC 的 Token 输出、AST 输出与退出码均与调整前一致。输入耗尽时的诊断位置按上述新约定独立检查。
- 开发指南中的两个 C++ 示例通过 `c++ -std=c++17 -Iinclude -fsyntax-only -x c++ -`，文档相对链接检查通过。当前源码中不再引用 `EndOfFile` 或 `END_OF_FILE`；旧版语言归档和历史验收记录保留其原有约定。

内部头文件声明整理的验收：

- 执行 `cmake --build build --parallel 6` 和 Visual Studio 开发环境下的 `cmake --build out/build/x64-debug --parallel 6`，均成功；`clang-format --dry-run --Werror src/parser/parser_impl.hpp src/parser/parser.cpp` 通过。
- 复用此前的 36 份临时输入，对照整理前后构建的 `--ast`，MinGW 和 MSVC 的 AST 输出与退出码均一致。未新增文件或测试，公开解析接口和文法保持不变。

贡献者为 Churk_Ben，使用 Codex 协助。关联 PR 待补充。
