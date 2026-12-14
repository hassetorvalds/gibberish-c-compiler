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
    return total;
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

类型可以由初始值推断，也可以显式标注。空列表和空字典需要类型标注。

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
| `(T1, T2, ...)` | 元组 | 不可变 | 每个位置固定类型 |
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

## 表达式与赋值

乘除和取模优先于加减，比较优先于逻辑运算。`&&`、`||` 和三元表达式按需计算，未选中的分支不会执行。完整优先级见[表达式文法](grammar.md#表达式)。

```rust
let x = 1 + 2 * 3;                   // 7
let ok = x != 0 && 21 / x == 3;      // x 为 0 时跳过除法
let sign = x > 0 ? 1 : (x < 0 ? -1 : 0);

let wide = x as i64;
let i = 3.5 as i32;                  // 截断为 3

var total = 0;
total += 1;
total = total * 2;
```

比较时操作数类型必须一致。`as` 允许标量间的显式转换和同类型转换，不能在不同容器类型之间转换。

赋值是语句，目标可以是可重新绑定的名字、可写字段或可写索引。`if`、`while`、`loop`、`for` 和 `match` 也都是语句。需要根据条件选择一个值时，使用 `条件 ? 真值 : 假值`。

## 函数

函数参数需要类型标注。标量按值复制，容器传递共享引用。有返回值的函数要显式写出 `return 表达式;`。省略返回类型表示返回 `()`，可以省略末尾的 `return;`。

```rust
fn add(a: i32, b: i32) -> i32 {
    return a + b;       // 必须显式 return
}

fn greet(name: str) {
    println!("hello, {}", name);
    // 无返回值函数不需要 return;
}
```

## 控制流

`break` 退出当前循环，`continue` 开始下一轮。计数式 `for` 在下一次判断条件之前执行更新项，因此计数器需要用 `var` 声明。

```rust
var n = 3;
if n > 0 {
    println!("positive");
} else if n == 0 {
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

`match` 按源码顺序尝试各分支，执行首个模式匹配且守卫成立的分支。枚举匹配必须覆盖所有变体，也可以用无守卫的 `_` 兜底。分支体可以写成块或以分号结束的表达式语句。

```rust
let s = Shape::Circle(2.0);
let e = Shape::Rect { w: 3.0, h: 4.0 };
let empty = Shape::Empty;

match s {
    Shape::Circle(r) => {
        println!("circle radius {}", r);
    }
    Shape::Rect { w, h } => {
        println!("rect {}x{}", w, h);
    }
    Shape::Empty => {
        println!("empty");
    }
}

// 字面量与变量绑定
let n = 2;
match n {
    0 => { println!("zero"); }
    1 => { println!("one"); }
    x => { println!("other: {}", x); }   // 变量绑定
}

// 带守卫
match n {
    x if x < 0 => { println!("negative"); }
    x if x == 0 => { println!("zero"); }
    _ => { println!("positive"); }
}

// 元组解构
let a = 1;
let b = 2;
match (a, b) {
    (0, 0) => { println!("origin"); }
    (x, 0) => { println!("on x-axis at {}", x); }
    (0, y) => { println!("on y-axis at {}", y); }
    (x, y) => { println!("({}, {})", x, y); }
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
