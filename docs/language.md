# GibCC 语言指南

[首页](../README.md) · [EBNF 文法](grammar.md) · [IR 翻译规则](lowering.md)

本文介绍新版语言的设计。当前的 `gibc` 还不能编译以下程序。示例使用 Rust 风格的语法，变量绑定、对象共享和返回值遵循下文的规则。

## 第一个程序

程序入口是无参数、无返回值的 `main`。下面的程序遍历列表，把元素相加，预期输出 `6`。

```rust
fn sum_list(xs: list<i32>) -> i32 {
    var total: i32 = 0;
    for x in xs {
        total = total + x;
    }
    total
}

fn main() {
    let a = [1, 2, 3];
    let s = sum_list(a);
    println!("{}", s);
}
```

可以在[完整翻译示例](lowering.md#完整示例)中查看编译器如何把这段循环展开为索引操作和条件跳转。

一个源文件可包含顶层常量（如 `const PI: f64 = 3.14159;`）、结构体、枚举、`impl` 块和函数。仅支持 `//` 行注释，包括行尾注释。下文的局部声明和语句均为函数体片段。

## 变量与绑定

`let` 固定名字指向的值，`var` 允许重新赋值。两者都需要初始值。能否修改对象的内容取决于对象的类型。

```rust
let x = 5;              // 不可重新绑定
var y = 10;             // 可以重新绑定
y = 20;                 // 合法
// x = 6;               // 编译错误

let a = [1, 2, 3];      // a 不能再指向别的 list
a.push(4);              // 但 list 内容可以改（对象可变）
// a = [5];             // 错误：a 绑定不可变

var b = [1, 2, 3];
b = [5];                // 合法：b 绑定可变
b.push(6);              // 合法：list 内容可变
```

类型可以由初始值推断，也可以显式标注。空列表 `[]` 和空字典 `{:}` 需要类型标注。单独的 `{}` 表示[空块](#块表达式)，值为 `()`。

```rust
let n: i32 = 5;         // 显式
let m = 5;              // 推断 i32
let s = "hello";        // 推断 str
let xs = [1, 2, 3];     // 推断 list<i32>
let empty: list<i32> = [];  // 空容器必须标注
```

## 类型与容器

| 类型 | 说明 | 可变 | 元素 |
| --- | --- | --- | --- |
| `i32` `u32` `i64` | 有符号/无符号整数 | 不可变 | — |
| `f64` | 浮点 | 不可变 | — |
| `bool` `char` | 布尔/字符 | 不可变 | — |
| `str` | 字符串（不可变） | 不可变 | `char` |
| `list<T>` | 列表 | 可变 | 类型 `T` |
| `dict<K, V>` | 字典 | 可变 | 键 `K`、值 `V` |
| `(T,)`、`(T1, T2, ...)` | 元组 | 不可变 | 每个位置固定类型 |
| `S`（struct 名） | 结构体 | 可变 | 字段类型固定 |
| `E`（enum 名） | 枚举 | 不可变 | 变体类型固定 |
| `()` | 单元（无返回值） | — | — |

表中的 `T`、`K`、`V` 代表具体类型。类型参数仅用于内建容器，不能自行定义泛型函数。列表的元素类型一致，字典的键和值分别有固定类型，元组中每个位置的类型可以不同。

```rust
// 列表中的元素必须同类型
let xs = [1, 2, 3];              // list<i32>
let ys: list<str> = ["a", "b"];
xs.push(4);
let first = xs[0];               // i32

// 空容器必须显式标注
let empty: list<f64> = [];
let counts: dict<str, i32> = {:};

// 字典的键为 str，值为 i32
let d: dict<str, i32> = {"a": 1, "b": 2};
let v = d["a"];                  // i32
let has = d.contains("a");       // bool

// 元组按位置访问
let t: (i32, str, bool) = (1, "hello", true);
let n = t.0;                     // i32
let s = t.1;                     // str

// 嵌套
let grid: list<list<i32>> = [[1, 2], [3, 4]];
let cell = grid[0][1];           // i32

// 字面量类型推断
let pairs = [(1, "a"), (2, "b")];  // list<(i32, str)>
```

列表下标越界或读取不存在的字典键会触发运行时 `panic`。可以在取值前用 `d.contains(k)` 检查键是否存在。列表和字典的 `clone()` 执行浅拷贝。

### 单元素元组

`(42)` 是分组表达式，值仍为整数 `42`。`(42,)` 是只含一个整数的元组。类型和模式中也要保留这个逗号。

```rust
let t: (i32,) = (42,);
let n = t.0;             // 42
match t {
    (v,) => println!("{}", v),
}
```

### 尾随逗号

用逗号分隔的非空列表都可以在最后一项后加一个逗号，包括函数参数和实参、字段、枚举变体、容器类型参数、元组、模式和 `match` 分支。尾随逗号不改变项数。单元素元组的逗号仍然必写。

```rust
let pair: (i32, str,) = (1, "one",);
let names: dict<i32, str,> = {
    1: "one",
    2: "two",
};
match pair {
    (id, name,) => println!("{} {}", id, name,),
}
```

## 表达式与赋值

乘除和取模优先于加减，比较优先于逻辑运算。`&&` 和 `||` 采用短路求值。按条件选择一个值时使用 [`if` 表达式](#条件表达式)。完整优先级见[表达式文法](grammar.md#表达式)。

```rust
let x = 1 + 2 * 3;                   // 7
let ok = x != 0 && 21 / x == 3;      // x 为 0 时跳过除法

let wide = x as i64;
let i = 3.5 as i32;                  // 截断为 3

var total = 0;
total += 1;
total = total * 2;
```

比较时操作数类型必须一致。`as` 允许标量间的显式转换和同类型转换，不能在不同容器类型之间转换。

赋值是语句，目标可以是可重新绑定的名字、可写字段或可写索引。`while`、`loop` 和 `for` 也都是语句。`if` 和 [`match`](#枚举与模式匹配) 可以取值，也可以独立使用。

### 块表达式

普通代码块可以用在需要表达式的位置。块内的语句按顺序执行。正常执行到块末尾时，最后一个没有分号的表达式称为**尾表达式**，它的值和类型就是整个块的值和类型。没有尾表达式时，块的值为 `()`。

```rust
let n = {
    let x = 2;
    x + 1
};                      // n 是 i32，值为 3
let u = { n + 1; };     // 内层分号丢弃了计算结果，u 为 ()
let v = {};             // 空块的值也是 ()
```

右花括号外的分号结束变量声明。块内声明的 `x` 只在块内可见。[函数体](#函数)也遵循相同的块取值规则。

### 条件表达式

`if` 后可以接任意多个 `elif` 分支，最后可以接一个 `else` 分支。各条件必须为 `bool`，按书写顺序依次检查。遇到第一个为真的条件后，执行对应的块并跳过其余条件和分支。所有条件都为假时执行 `else` 块。所有正常结束的分支必须给出相同类型的值。

```rust
let max = if a > b { a } else { b };
let sign = if x > 0 {
    1
} elif x < 0 {
    -1
} else {
    0
};
```

省略 `else` 等价于写了 `else {}`，因此整个表达式的类型为 `()`。独立使用的 `if` 可以省略末尾分号。

```rust
if x > 0 { println!("positive"); }
// let n = if x > 0 { 1 };  // 错误：真分支为 i32，隐含的假分支为 ()
```

通过 `return`、`break` 或 `continue` 提前离开的路径不参与结果类型检查。下例中只有 `x` 非零时才会给 `q` 赋初值。

```rust
fn quotient(x: i32) -> i32 {
    let q = if x == 0 { return 0; } else { 12 / x };
    return q;
}
```

## 函数

函数参数需要类型标注。标量按值复制，容器传递共享引用。省略返回类型表示返回 `()`。

函数正常执行到末尾时，返回函数体的值。末尾可以直接写一个表达式，也可以显式写 `return 表达式;`。`return` 会立即退出整个函数。

```rust
fn add(a: i32, b: i32) -> i32 {
    a + b
}

fn divide(a: i32, b: i32) -> i32 {
    if b == 0 { return 0; }
    a / b
}

fn greet(name: str) {
    println!("hello, {}", name);
}
```

`add` 中的 `a + b` 与 `return a + b;` 等价。若写成 `a + b;`，分号会丢弃结果，函数体的值变为 `()`，与声明的 `i32` 不符。若所有分支都已显式返回，函数末尾无需再写表达式。

## 控制流

`break` 退出当前循环，`continue` 开始下一轮。计数式 `for` 在下一次判断条件之前执行更新项，因此计数器需要用 `var` 声明。

```rust
var n = 3;
if n > 0 {
    println!("positive");
} elif n == 0 {
    println!("zero");
} else {
    println!("negative");
}

// while
while n > 0 {
    n = n - 1;
}

// loop（无限循环）
loop {
    if n == 0 { break; }
    n -= 1;
}

// for：C 风格计数循环
for (var i = 0; i < 10; i += 1) {
    println!("{}", i);
}

// for-in：迭代循环
for x in [1, 2, 3] {
    println!("{}", x);
}
```

迭代式 `for` 还可以按模式解构元素。范围、字符串和字典等迭代源的支持计划见[待定设计](development.md#待定设计)。

```rust
let pairs = [(1, "a"), (2, "b")];
for (id, name) in pairs {
    println!("{} {}", id, name);
}
for i in 0..10 {                  // 不含 10
    println!("{}", i);
}
for i in 0..=10 {                 // 闭区间
    println!("{}", i);
}
for c in "hello" {                // 字符串逐字符
    println!("{}", c);
}
let d = {"a": 1, "b": 2};
for k in d {                      // 字典逐键
    println!("{}", k);
}
```

## 结构体与方法

`impl` 中没有 `self` 的关联函数通过 `::` 调用。方法的第一个参数写作 `self`，调用 `p.norm()` 时会自动把 `p` 作为首参传入，等价于 `Point::norm(p)`。方法通过共享引用读写结构体字段。

```rust
struct Point { x: f64, y: f64 }

impl Point {
    // 关联函数（无 self，类似静态方法）
    fn new(x: f64, y: f64) -> Point {
        return Point { x, y };      // 字段简写
    }
    // 方法（第一个参数是 self）
    fn norm(self) -> f64 {
        return (self.x * self.x + self.y * self.y).sqrt();
    }
    fn shift(self, dx: f64, dy: f64) {
        self.x += dx;               // 可修改字段（struct 是可变对象）
        self.y += dy;
    }
}

fn main() {
    let p = Point::new(3.0, 4.0);
    let len = p.norm();             // 5.0
    p.shift(1.0, 1.0);
    println!("{}", p.x);            // 4.0
}
```

## 枚举与模式匹配

枚举变体可以携带位置字段、具名字段，也可以没有字段。建议通过 `match` 解构变体后再使用其字段。

```rust
enum Shape {
    Circle(f64),                    // 元组变体
    Rect { w: f64, h: f64 },        // 结构体变体
    Empty,                          // 单元变体
}
```

`match` 对被匹配的表达式只求值一次，按源码顺序尝试各分支，执行首个模式匹配且守卫成立的分支。选中分支的值就是整个 `match` 的值。

`=>` 右侧写一个表达式。需要多条语句时可以用[块表达式](#块表达式)。相邻分支之间用逗号分隔，即使前一个分支以 `}` 结束也要写逗号。最后一个分支的逗号可省略。

```rust
let s = Shape::Circle(2.0);
let area = match s {
    Shape::Circle(r) => {
        let r2 = r * r;
        PI * r2
    },
    Shape::Rect { w, h } => w * h,
    Shape::Empty => 0.0,
};
```

圆形分支中，分号结束 `r2` 的声明，尾表达式 `PI * r2` 给出面积。若在尾表达式后加分号，该分支的值就会变成 `()`，与其他分支的 `f64` 类型不一致。

与 [`if` 表达式](#条件表达式)一样，所有正常结束的分支结果类型必须一致。通过 `return`、`break` 或 `continue` 提前离开的路径不参与类型统一。

取值时必须覆盖所有可能的输入。即使独立使用，枚举匹配也必须穷尽。守卫可能为假，可以用无守卫的 `_` 兜底。独立使用的 `match` 可以省略末尾分号。

```rust
let s = Shape::Circle(2.0);
let e = Shape::Rect { w: 3.0, h: 4.0 };
let empty = Shape::Empty;

match s {
    Shape::Circle(r) => println!("circle radius {}", r),
    Shape::Rect { w, h } => println!("rect {}x{}", w, h),
    Shape::Empty => println!("empty"),
}

// 字面量与变量绑定
let n = 2;
match n {
    0 => println!("zero"),
    1 => println!("one"),
    x => println!("other: {}", x),   // 变量绑定
}

// 带守卫
match n {
    x if x < 0 => println!("negative"),
    x if x == 0 => println!("zero"),
    _ => println!("positive"),
}

// 元组解构
let a = 1;
let b = 2;
match (a, b) {
    (0, 0) => println!("origin"),
    (x, 0) => println!("on x-axis at {}", x),
    (0, y) => println!("on y-axis at {}", y),
    (x, y) => println!("({}, {})", x, y),
}
```

或模式 `P1 | P2` 是仅用于 `match` 的候选语法。错误处理可用自定义枚举表示成功或失败，再用 `match` 显式处理。

## 内建函数与方法

`println!` 写入标准输出，`eprintln!` 写入标准错误。两者使用 `{}` 作为格式占位符。

```rust
let x = 5;
println!("value {}", x);
eprintln!("error {}", x);
```

| 接收者 | 方法 |
| --- | --- |
| `str` | `len()`、`contains(sub)`、`split(sep)` |
| `list<T>` | `len()`、`push(x)`、`pop()`、`insert(i, x)`、`remove(i)`、`contains(x)`、`clone()` |
| `dict<K, V>` | `len()`、`contains(k)`、`remove(k)`、`keys()`、`values()`、`clone()` |
| 标量等 | `to_str()` |
| `f64` | `sqrt()`、`abs()`、`floor()`、`ceil()`、`pow(e: f64)` |

## 不支持的特性

| 特性 | 取舍 |
| --- | --- |
| 指针 `*const` / `*mut`、裸地址 | 采用共享引用语义 |
| `&` / `&mut` / `*`（解引用） | `*` 仅作乘法 |
| 借用检查、生命周期 `'a` | 语义简化 |
| `mut` 关键字 | 由 `var` / `let` 替代 |
| 泛型函数 `fn f<T>(...)` | 类型系统简化 |
| trait、`dyn` 分发 | 不支持 |
| 定长数组 `[T; N]` | 由 `list<T>` 替代 |
| `union` | 用 `enum` 替代 |
| `Result` 传播后缀 `?` | 用 `match` 显式处理 |
| `macro_rules!`、`#[...]` | 保留内建 `println!`、`eprintln!` |
| `unsafe`、`extern "C"` | 不支持 |
| `mod` / `use` / `pub` | 单文件、全公开 |
| 并发（thread / async / await） | 不支持 |
| 运算符重载 | 不支持 |
| `Option` / `Result` 作为内建类型 | 可以用 `enum` 自行定义 |
| 块注释、`#define`、`#include` | 仅支持行注释，不引入预处理器 |
