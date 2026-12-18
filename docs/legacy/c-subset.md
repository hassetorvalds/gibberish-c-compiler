# 旧版 C 子集设计

> 本页归档 GibCC 早期支持的 C 子集设计。当前编译器采用 [Gibberish 文法](../grammar.md#词法)，示例见[语言指南](../language.md)。

## 程序范围

一个源文件只定义一个无参数的 `int main()`。程序可以提前返回，函数体最后一项仍须是显式的 `return 表达式;`。这一限制由语义分析检查。

第一版不支持预处理、输入输出库、全局变量、自定义函数、数组、指针、浮点、字符串、递增递减或复合赋值。不做优化和未初始化读取分析。

## 词法规则

| 类别 | 规则 |
| --- | --- |
| 标识符 | `[A-Za-z_][A-Za-z0-9_]*`，区分大小写。`main` 是标识符，解析函数头时检查其拼写 |
| 关键字 | `int`、`if`、`else`、`while`、`for`、`break`、`continue`、`return` |
| 十进制整数 | `0` 或 `[1-9][0-9]*`，正负号独立分词，不支持八进制和十六进制 |
| 运算符 | `+`、`-`、`*`、`/`、`%`、`=`、`==`、`!=`、`<`、`<=`、`>`、`>=`、`!`、`&&`、`\|\|` |
| 分隔符 | `(`、`)`、`{`、`}`、`;` |
| 忽略项 | 空白、从 `//` 到行尾的注释、从 `/*` 到第一个 `*/` 的块注释 |

按最长匹配扫描，读完整个标识符后再判断关键字，例如 `format` 是一个标识符。遇到连续的 `++` 或 `--` 应报告不支持的运算符，避免把 `x--1` 误解为 `x - -1`。非法字符和未闭合的块注释均为词法错误。Token 保留原文与从 1 开始的起始行列，序列末尾追加 EOF。

## EBNF

双引号表示字面量，方括号表示可选，花括号表示重复零次或多次，竖线表示选择。`Identifier` 和 `Integer` 分别表示标识符和十进制整数 Token。`"main"` 匹配原文为 main 的标识符。

```ebnf
Program     ::= "int" "main" "(" ")" Block EOF
Block       ::= "{" { Declaration ";" | Statement } "}"
Declaration ::= "int" Identifier [ "=" Expression ]
Assignment  ::= Identifier "=" Expression

Statement   ::= Block
              | Assignment ";"
              | "if" "(" Expression ")" Statement [ "else" Statement ]
              | "while" "(" Expression ")" Statement
              | ForStatement
              | "break" ";"
              | "continue" ";"
              | "return" Expression ";"

ForStatement ::= "for" "(" [ Declaration | Assignment ] ";"
                           [ Expression ] ";"
                           [ Assignment ] ")" Statement
```

`else` 归属最近的未匹配 `if`。声明作为块内条目或循环初始化项出现。赋值不能嵌入表达式，因此不支持 `a = b = 1;`。空块 `{}` 合法，单独的空语句 `;` 不在首版范围内。

### 表达式

下列规则从低到高排列优先级。同层二元运算从左向右结合，一元运算从右向左结合。

```ebnf
Expression     ::= LogicalOr
LogicalOr      ::= LogicalAnd { "||" LogicalAnd }
LogicalAnd     ::= Equality { "&&" Equality }
Equality       ::= Relational { ( "==" | "!=" ) Relational }
Relational     ::= Additive { ( "<" | "<=" | ">" | ">=" ) Additive }
Additive       ::= Multiplicative { ( "+" | "-" ) Multiplicative }
Multiplicative ::= Unary { ( "*" | "/" | "%" ) Unary }
Unary          ::= ( "+" | "-" | "!" ) Unary | Primary
Primary        ::= Integer | Identifier | "(" Expression ")"
```

整数零为假，非零为真。比较和逻辑运算返回 0 或 1。`&&` 在左侧为假时跳过右侧，`||` 在左侧为真时跳过右侧。

## 作用域与循环控制

- 每个块引入作用域。同层重复声明、使用或写入未声明的变量均为语义错误。内层允许遮蔽外层变量，变量名从声明符之后开始可见。
- `for` 的初始化只执行一次。初始化声明的变量在条件、更新项和循环体中可见，离开循环后失效。省略条件视为恒真，省略初始化或更新项则跳过相应操作。
- `break` 和 `continue` 只作用于最内层循环。在循环外使用时报告语义错误。

| 循环 | 正常完成一轮或执行 `continue` | 执行 `break` |
| --- | --- | --- |
| `while` | 重新检查条件 | 跳到循环之后 |
| `for` | 先执行更新项，再检查条件 | 跳过更新项，跳到循环之后 |

## 示例与预期结果

```c
int main() {
    int sum = 0;
    for (int i = 0; ; i = i + 1) {
        if (i == 5) break;
        if (i % 2 == 0) continue;
        sum = sum + i;
    }
    return sum;
}
```

程序只累加 1 和 3，返回 4。若 `continue` 跳过更新项，程序会停留在 `i == 0`。若在循环后改为 `return i;`，则应报告变量 `i` 未声明。


## 旧版编译计划

1. **词法分析**　手写扫描器，记录每个 Token 的种类、原文和起始行列。优先匹配双字符运算符，区分注释和除法。
2. **语法分析**　使用递归下降解析器构建抽象语法树（AST），保留源码位置。按优先级分层解析表达式，同级二元运算符按左结合处理。
3. **语义分析**　用作用域栈管理符号表，为每个声明分配唯一编号，将变量引用绑定到可见范围内最近的声明。
4. **中间代码生成**　遍历完成名称绑定的 AST，生成四元式 `(op, arg1, arg2, result)`。独立的打印器将指令序列格式化为三地址码。

逻辑运算采用短路求值。`a && b` 仅在 `a` 为真时计算 `b`，`a || b` 仅在 `a` 为假时计算 `b`。当逻辑表达式用于赋值或返回时，生成的代码在真假两个分支中分别写入 `1` 和 `0`，再汇合。

旧版计划让以下选项分别运行到指定阶段。表中的 AST、语义检查和三地址码输出均为旧版设想；命令保留历史写法，其中的示例文件已移除。

| 命令 | 输出 | 状态 |
| --- | --- | --- |
| `./build/gibc --tokens examples/sum.c` | 带行列号的 Token 列表 | 已实现 |
| `./build/gibc --ast examples/sum.c` | 缩进展示的语法树 | 计划中 |
| `./build/gibc --check examples/sum.c` | 语义检查结果 | 计划中 |
| `./build/gibc --ir examples/sum.c` | 三地址码 | 计划作为首版默认模式 |

### 求和示例

旧版 `sum.c` 计算 1 到 10 之间所有偶数的和，预期返回 30。旧版设计中的三地址码如下。

```text
func main
  i.0 = 1
  sum.1 = 0
L0:
  ifFalse i.0 <= 10 goto L2
  t0 = i.0 % 2
  ifFalse t0 == 0 goto L1
  t1 = sum.1 + i.0
  sum.1 = t1
L1:
  t2 = i.0 + 1
  i.0 = t2
  goto L0
L2:
  return sum.1
end
```

## 旧版测试计划

- **阶段输出**　比较示例程序的 Token、AST 和三地址码与预期结果，确保编号稳定且每个跳转目标恰好定义一次。
- **表达式与控制流**　覆盖运算优先级、左结合、变量遮蔽、嵌套分支、零次循环、多层循环及 `break` 和 `continue` 的跳转目标。用 `0 && (1 / 0)` 和 `1 || (1 / 0)` 检查短路求值。
- **结果对照**　用独立测试脚本解释执行三地址码，设置执行步数上限。将结果与系统 C 编译器编译运行同一程序的退出码比较。对照用例须避免未定义行为，并将返回值限制在 0 到 255。
- **错误诊断**　覆盖非法字符、未闭合注释、缺少分号或右括号、重复声明和未声明变量。检查退出码、错误阶段及源码位置，确保失败时不输出残缺的中间代码。
