# GibCC 文法参考

[首页](../README.md) · [语言指南](language.md) · [待定设计](development.md#待定设计)

本文描述新版语言的 EBNF，起始符号为 `Program`。引号包围终结符，`(...)` 分组，`|` 表示选择，`?`、`*`、`+` 分别表示可选、零次或多次、一次或多次。`(* ... *)` 是文法注释。

文法根据语言示例补入了 `self`、内建输出和迭代范围的写法。范围（`..`、`..=`）与或模式（`P1 | P2`）仍为候选语法。

## 词法

扫描时跳过空白和 `//` 行注释。关键字、布尔字面量和内建类型名不能作普通标识符。`AnyCharExceptQuote`、`AnyCharExceptQuoteDouble` 分别指单引号、双引号之外的字符，`AnyCharExceptNewline` 指换行符之外的字符。

```ebnf
(* 标识符 *)
Ident       ::= (Letter | "_") (Letter | Digit | "_")*
Letter      ::= "a".."z" | "A".."Z"
Digit       ::= "0".."9"

(* 整数字面量 *)
IntLit      ::= DecInt | HexInt
DecInt      ::= Digit (Digit | "_")*
HexInt      ::= "0x" HexDigit (HexDigit | "_")*
HexDigit    ::= "0".."9" | "a".."f" | "A".."F"

(* 浮点字面量 *)
FloatLit    ::= Digit (Digit | "_")* "." Digit (Digit | "_")* (ExpPart)?
              | Digit (Digit | "_")* ExpPart
ExpPart     ::= ("e" | "E") ("+" | "-")? Digit+

(* 字符与字符串 *)
CharLit     ::= "'" (Escape | AnyCharExceptQuote) "'"
StringLit   ::= '"' (Escape | AnyCharExceptQuoteDouble)* '"'
Escape      ::= "\\" ( "n" | "t" | "r" | "0" | "\\" | "'" | '"' | "u" "{" HexDigit+ "}" )

(* 布尔 *)
BoolLit     ::= "true" | "false"

(* 关键字（保留字，不能作 Ident） *)
Kw          ::= "let" | "var" | "const" | "fn" | "struct" | "enum" | "impl"
              | "if" | "else" | "while" | "loop" | "for" | "in"
              | "match" | "return" | "break" | "continue"
              | "self" | "as"

(* 预声明类型名（保留字，不能作 Ident） *)
BuiltinType ::= SimpleType | "list" | "dict"
SimpleType  ::= "i32" | "u32" | "i64" | "f64" | "bool" | "char"
              | "str"

(* 运算符 *)
Op          ::= "+" | "-" | "*" | "/" | "%"
              | "==" | "!=" | "<" | "<=" | ">" | ">="
              | "&&" | "||" | "!"
              | "=" | "+=" | "-=" | "*=" | "/=" | "%="
              | "?" | ":"
              | "->" | "=>"
              | ".." | "..=" | "|"                  (* 范围与或模式，候选 *)

(* 分隔符 *)
Punct       ::= "(" | ")" | "[" | "]" | "{" | "}"
              | "," | ";" | "." | "::"

(* 空白与注释 *)
Whitespace  ::= (" " | "\t" | "\r" | "\n")+
LineComment ::= "//" AnyCharExceptNewline*
```

## 程序结构

```ebnf
Program     ::= Item* EOF
Item        ::= ConstItem
              | StructItem
              | EnumItem
              | ImplItem
              | FnItem

ConstItem   ::= "const" Ident ":" Type "=" Expr ";"

StructItem  ::= "struct" Ident "{" FieldList? "}"
FieldList   ::= Field ("," Field)* ","?
Field       ::= Ident ":" Type

EnumItem    ::= "enum" Ident "{" VariantList? "}"
VariantList ::= Variant ("," Variant)* ","?
Variant     ::= Ident                                 (* 单元变体 *)
              | Ident "(" TypeList? ")"              (* 元组变体 *)
              | Ident "{" FieldList? "}"             (* 结构体变体 *)
TypeList    ::= Type ("," Type)* ","?

ImplItem    ::= "impl" Ident "{" FnItem* "}"

FnItem      ::= "fn" Ident "(" ParamList? ")" ("->" Type)? Block
ParamList   ::= Param ("," Param)* ","?
Param       ::= "self"                              (* 仅 impl 内方法首参 *)
              | Ident ":" Type
```

## 类型

```ebnf
Type        ::= SimpleType
              | "list" "<" Type ">"
              | "dict" "<" Type "," Type ">"
              | "(" ")"                             (* 单元类型 *)
              | "(" Type "," Type ("," Type)* ")"   (* 元组类型，至少 2 元 *)
              | Ident                                (* struct 或 enum 类型名 *)
```

`list` 和 `dict` 是保留的容器名，使用时要写完整的类型参数。元组至少有两个元素，`()` 表示单元类型。

## 语句

```ebnf
Block       ::= "{" Stmt* "}"

Stmt        ::= LetStmt
              | VarStmt
              | AssignStmt
              | ExprStmt
              | IfStmt
              | WhileStmt
              | LoopStmt
              | ForCStmt
              | ForInStmt
              | MatchStmt
              | ReturnStmt
              | BreakStmt
              | ContinueStmt
              | Block

LetStmt     ::= "let" Ident (":" Type)? "=" Expr ";"
VarStmt     ::= "var" Ident (":" Type)? "=" Expr ";"

AssignStmt  ::= AssignTarget AssignOp Expr ";"
AssignTarget ::= Ident Access* | "self" Access+
Access       ::= "." Ident | "[" Expr "]"
AssignOp    ::= "=" | "+=" | "-=" | "*=" | "/=" | "%="

ExprStmt    ::= Expr ";"

IfStmt      ::= "if" Expr Block ("else" (IfStmt | Block))?
WhileStmt   ::= "while" Expr Block
LoopStmt    ::= "loop" Block

(* C 风格计数循环 *)
ForCStmt    ::= "for" "(" ForInit? ";" Expr? ";" ForStep? ")" Block
ForInit     ::= "let" Ident (":" Type)? "=" Expr
              | "var" Ident (":" Type)? "=" Expr
              | AssignTarget AssignOp Expr
ForStep     ::= AssignTarget AssignOp Expr
              | Expr

(* 迭代循环 *)
ForInStmt   ::= "for" Pattern "in" Iterable Block
Iterable    ::= Expr ((".." | "..=") Expr)?         (* 范围为候选语法 *)

MatchStmt   ::= "match" Expr "{" MatchArm* "}"
MatchArm    ::= Pattern ("if" Expr)? "=>" MatchBody
MatchBody   ::= Block
              | Expr ";"

ReturnStmt  ::= "return" Expr? ";"
BreakStmt   ::= "break" ";"
ContinueStmt::= "continue" ";"
```

## 表达式

二元运算符按优先级从低到高排列，同级从左向右结合。后缀操作可以串联。`Path` 可以表示变量、变体、类型或关联函数，具体含义由名称解析确定。

```ebnf
(* 优先级从低到高 *)
Expr        ::= TernaryExpr
TernaryExpr ::= OrExpr ("?" Expr ":" Expr)?

OrExpr      ::= AndExpr ("||" AndExpr)*
AndExpr     ::= EqExpr ("&&" EqExpr)*
EqExpr      ::= CmpExpr (("==" | "!=") CmpExpr)*
CmpExpr     ::= AddExpr (("<" | "<=" | ">" | ">=") AddExpr)*
AddExpr     ::= MulExpr (("+" | "-") MulExpr)*
MulExpr     ::= UnaryExpr (("*" | "/" | "%") UnaryExpr)*

UnaryExpr   ::= ("-" | "!") UnaryExpr
              | CastExpr
CastExpr    ::= PostfixExpr ("as" Type)*

PostfixExpr ::= PrimaryExpr PostfixOp*
PostfixOp   ::= "(" ArgList? ")"        (* 函数/方法调用 *)
              | "." Ident               (* 字段访问或方法名 *)
              | "." IntLit              (* tuple 位置访问 *)
              | "[" Expr "]"            (* 索引访问 *)

ArgList     ::= Expr ("," Expr)* ","?

PrimaryExpr ::= Literal
              | "self"
              | PrintCall
              | "(" Expr ")"             (* 分组 *)
              | "(" ")"                  (* 单元字面量 *)
              | "(" Expr "," Expr ("," Expr)* ","? ")"    (* 元组字面量 *)
              | "[" ExprList? "]"        (* 列表字面量 *)
              | "{" DictEntryList? "}"   (* 字典字面量 *)
              | Path "{" FieldInitList? "}"  (* 结构体/结构体变体构造 *)
              | Path                     (* 后接实参时由 PostfixOp 处理 *)

PrintCall   ::= ("println" | "eprintln") "!" "(" ArgList? ")"

ExprList    ::= Expr ("," Expr)* ","?

DictEntryList ::= DictEntry ("," DictEntry)* ","?
DictEntry   ::= Expr ":" Expr

FieldInitList ::= FieldInit ("," FieldInit)* ","?
FieldInit   ::= Ident ":" Expr
              | Ident                    (* 简写：x 等价于 x: x *)

Path        ::= Ident ("::" Ident)?

Literal     ::= IntLit | FloatLit | StringLit | CharLit | BoolLit
```

`PrintCall` 用来描述[内建输出](language.md#内建函数与方法)的调用形式。这里的 `!` 仅适用于两个内建名字，不引入用户宏。

## 模式

```ebnf
Pattern     ::= PatternAtom ("|" PatternAtom)*        (* 或模式仅限 match，候选 *)
PatternAtom ::= "_"                                   (* 通配 *)
              | Ident                                 (* 变量绑定 *)
              | Literal                               (* 字面量 *)
              | Path                                  (* 单元变体 *)
              | Path "(" PatternList? ")"             (* 元组变体 *)
              | Path "{" FieldPatList? "}"            (* 结构体变体 *)
              | "(" Pattern "," Pattern ("," Pattern)* ")"   (* 元组模式 *)
PatternList ::= Pattern ("," Pattern)* ","?
FieldPatList::= FieldPat ("," FieldPat)* ","?
FieldPat    ::= Ident ":" Pattern
              | Ident                                 (* 简写，变量绑定同名 *)
```

## 解析约定

- **结构体字面量**　在 `if`、`while`、`for-in` 和 `match` 的头部，紧跟表达式的 `{` 开始语句块或分支列表。需要构造结构体时加括号，例如 `if (Point { x: 1.0, y: 2.0 }.norm() > 0.0) { ... }`。
- **两种循环**　`for (` 也可能是元组解构。遇到 `for (x, y) in pairs` 时应识别为迭代循环，计数循环的括号中则有两个顶层分号。
- **赋值目标**　先解析表达式。若下一项为 `AssignOp`，检查左侧是否符合 `AssignTarget`，否则报告不可赋值。方法体可用 `self.x += dx;` 写入字段。
- **调用与构造**　`f(x)`、`Point::new(x)` 和 `Shape::Circle(x)` 均可按路径和调用后缀解析。模式中的裸名字也需要区分绑定与单元变体。
- **范围**　`0..10` 不包含上界，`0..=10` 包含上界。数字后的点只有在后接数字时才能构成浮点数的小数部分。

## 语义约束

- 程序入口 `main` 无参数，返回 `()`。`self` 只能作为 `impl` 方法的首个参数，并在该方法中使用。
- 内建类型名不能用作结构体或枚举名。容器元素类型、字段类型与函数签名在类型检查阶段验证。
- `let` 声明的名字不能重新绑定。写字段或索引还需验证对应对象允许修改，详见[变量与绑定](language.md#变量与绑定)。
- `as` 允许标量之间的转换和同类型转换，不允许不同容器类型之间的转换。
- `match` 对枚举必须穷尽。守卫可能失败，带守卫的分支不能单独保证覆盖。或模式和枚举字段访问的限制见[待定设计](development.md#待定设计)。
