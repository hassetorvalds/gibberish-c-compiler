# GibCC 首版语言规范

一个源文件只定义一个无参数的 `int main()`。程序可以提前返回，函数体最后一项仍须是显式的 `return 表达式;`。这一限制由语义分析检查。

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
