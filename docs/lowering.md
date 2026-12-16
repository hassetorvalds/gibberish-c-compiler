# 从 AST 到 IR

[首页](../README.md) · [语言指南](language.md) · [IR 指令集](ir.md)

本页描述 GibCC 如何将 Gibberish 程序的 AST 翻译为三地址码。翻译前须完成名称绑定和类型检查。`<e→%t>` 表示生成表达式 `e` 的求值指令，结果记为 `%t`。`slot(x)` 表示变量 `x` 的栈槽。每次展开规则都要分配新的临时值和标签。表内分号分隔多条指令。

## 声明与赋值

`alloca` 统一放在函数入口，`store` 保留在声明或赋值发生的位置。`let` 和 `var` 的区别由类型检查器处理。

| AST | IR | 说明 |
| --- | --- | --- |
| `let x = e;` | `%v_x = alloca; <e→%t>; store %v_x, %t` | 类型标注不额外生成指令 |
| `var x = e;` | 同上 | 允许重新绑定 |
| `let _ = e;` | `<e→%t>` | 保留求值，不分配绑定槽 |
| `let (x, _) = e;` | `<e→%t>; %x = tuple_get %t, 0; store slot(x), %x` | 只提取第一个元素 |
| `var Point { x: a, y: _ } = e;` | `<e→%p>; %x = struct_get %p, <x_idx>; store slot(a), %x` | 按字段名确定位置 |
| `let UserId::Id(n,) = id;` | `<id→%e>; %n = enum_field %e, 0; store slot(n), %n` | 单变体枚举，不需要测试标签 |
| `x = e;` | `<e→%t>; store slot(x), %t` | 赋值 |
| `x += e;` | `<e→%t>; %t2 = load slot(x); %t3 = add %t2, %t; store slot(x), %t3` | 复合赋值展开 |
| `x -= e;` | 类似 `+=`，用 `sub` | `*=`、`/=`、`%=` 分别使用 `mul`、`div`、`mod` |
| `p.f = e;` | `<e→%t>; <p→%h>; struct_set %h, <field_idx>, %t` | 字段赋值 |
| `a[i] = e;` | `<e→%v>; <a→%h>; <i→%idx>; list_set %h, %idx, %v` | 列表索引赋值 |
| `d[k] = e;` | `<e→%v>; <d→%h>; <k→%key>; dict_set %h, %key, %v` | 字典赋值 |

解构声明只对初始值求值一次，再递归提取子模式需要的值，分别写入各名字的槽位。类型检查已保证匹配成功，无需生成失败分支。

按[赋值求值顺序](language.md#赋值目标与求值顺序)，先保存右值，再从左到右求出目标位置。若目标为字段或索引，保存接收者句柄和字段位置、下标或键。普通赋值直接写入。复合赋值复用这些临时值读取旧值和写回结果。例如 `get_list()[next_index()] += delta();` 生成以下指令。

```text
%rhs = call @delta()
%xs = call @get_list()
%idx = call @next_index()
%old = list_get %xs, %idx
%new = add %old, %rhs
list_set %xs, %idx, %new
```

对 `pair.0[i] += e;`，接收者通过一次 `tuple_get` 取得。对字典的复合赋值，先用 `dict_get` 读取已有值，成功后才执行运算和 `dict_set`。如果越界、缺键或算术溢出导致 `panic`，不执行写回。

## 表达式求值

| AST | IR | 说明 |
| --- | --- | --- |
| `42`（整数字面量） | `%t = const_i32 42` | 此处假设类型为 `i32` |
| `3.14` | `%t = const_f64 3.14` | |
| `"hi"` | `%t = const_str <idx>` | 常量池登记 |
| `'a'` | `%t = const_char 97` | |
| `'🙂'` 或 `'\u{1F642}'` | `%t = const_char 128578` | 同一个 Unicode 标量值 |
| `true` | `%t = const_bool 1` | |
| `x`（变量引用） | `%t = load slot(x)` | |
| `a + b` | `<a→%t1>; <b→%t2>; %t = add %t1, %t2` | 其余二元运算类似 |
| `-a` | `<a→%t>; %t2 = neg %t` | |
| `!a` | `<a→%t>; %t2 = not %t` | |
| `a == b` | `<a→%t1>; <b→%t2>; %t = eq %t1, %t2` | |
| `a != b` | `<a→%t1>; <b→%t2>; %t = neq %t1, %t2` | 与相等比较共用同一套规则 |
| `x as i64` | `<x→%t>; %t2 = cast_i64 %t` | 按目标类型选 cast 指令 |
| `(e)` | `<e→%t>`（无额外指令） | 分组 |

生成 `const_char` 或登记字符串常量前，编译器已完成[转义检查和解码](language.md#字符与字符串转义)。常量池保存解码后的字符串，例如 `"\\n"` 保存反斜杠和字母 `n`。运行时读取常量或格式化输出时不再解码源码转义。

生成 IR 前须完成[上下文类型推断](language.md#字面量的上下文类型)。按确定的类型选择整数常量指令，空列表和空字典沿用 `list_new 0` 和 `dict_new`。例如 `-2147483648` 按 `i32` 检查通过后可直接生成 `const_i32 -2147483648`。

整数运算按静态类型执行[溢出检查](language.md#整数溢出)。常量折叠须保留原有控制流中的错误行为。即使能提前确定某个加法会溢出，也只能在执行到该运算时触发 `panic`，短路跳过的运算不得触发错误。

生成 `eq` 和 `neq` 时，根据静态类型选择[内容比较](language.md#相等比较)逻辑。容器类型参数擦除前须确定元素的比较方式，不能只比较句柄。列表可先检查长度，再逐项比较。枚举先比较标签，只有标签相同时才读取对应字段。任一成员不同即可结束比较。两次比较之间若可能通过别名修改内容，须重新读取当前值。

对可能有[循环引用](language.md#循环引用与共享)的值，每次顶层 `eq` 或 `neq` 使用独立的已访问集合，所有递归分支共享该集合。首次遇到一对引用对象时，在比较成员前记下有序对 `(左对象标识, 右对象标识)`。再次遇到同一对时跳过当前分支，继续检查其余成员。若只有一侧的对象重复出现，仍须检查这个新组合。比较结束后丢弃集合，`neq` 只对最终结果取反。

字典的 `eq` 先比较 `dict_len`，长度不同即返回假。长度相同时遍历左侧的键值对，用 `dict_contains` 检查右侧是否有等价键。缺键立即返回假，存在时才用 `dict_get` 读取并按普通 `eq` 递归比较对应值。所有键值对都匹配时返回真。即使两侧句柄相同，也要考虑值中含 NaN 时比较可能为假。

### 短路求值

逻辑短路和 `if` 取值共用同一种控制流。每个条件至多求值一次，正常到达汇合点的分支把结果写到函数入口分配的 `%tmp_r`，汇合后再读取。

例如 [`0 <= x && x < 100`](language.md#比较运算) 先生成 `le`，仅在结果为真时执行右侧的 `lt`。源码中若将 `x` 的两处引用都换成 `get_value()`，右侧执行时会再次调用该函数。

| 表达式 | 条件 | 真分支 | 假分支 |
| --- | --- | --- | --- |
| `a && b` | `a` | 求值 `b` | `const_bool 0` |
| `a \|\| b` | `a` | `const_bool 1` | 求值 `b` |
| `if c { x } else { y }` | `c` | 求值块 `{ x }` | 求值块 `{ y }` |

以 `if c { x } else { y }` 为例，下面假设两个分支都能正常结束。

```text
    <c→%cond>
    br_cond %cond, L_true, L_false
L_true:
    <x→%x>
    store %tmp_r, %x
    br L_end
L_false:
    <y→%y>
    store %tmp_r, %y
    br L_end
L_end:
    %r = load %tmp_r
```

## 容器与复合类型

### 构造

| AST | IR |
| --- | --- |
| `[e1, e2, e3]` | `%l = list_new 3;`<br>`<e1→%v1>; list_push %l, %v1;`<br>`<e2→%v2>; list_push %l, %v2;`<br>`<e3→%v3>; list_push %l, %v3` |
| `[]` | `%l = list_new 0` |
| `{:}` | `%d = dict_new` |
| `{"a": 1, "b": 2}` | `%d = dict_new;`<br>`<"a"→%k1>; <1→%v1>; dict_set %d, %k1, %v1;`<br>`<"b"→%k2>; <2→%v2>; dict_set %d, %k2, %v2` |
| `(e,)` | `<e→%v>; %t = tuple_new %v` |
| `(e1, e2)` | `<e1→%v1>; <e2→%v2>; %t = tuple_new %v1, %v2` |
| `\|:\|` | `%r = record_new` |
| `\|x: e1, y: e2\|` | `<e1→%v1>; <e2→%v2>; %r = record_new %v1, %v2`（假定字段位置依次为 `x`、`y`） |
| `Point { x: e1, y: e2 }` | `<e1→%v1>; <e2→%v2>; %p = struct_new %v1, %v2`（字段按结构体声明顺序） |
| `Shape::Circle(e,)` | `<e→%v>; %en = enum_make <Circle_idx>, %v` |
| `Shape::Rect \|w: e1, h: e2\|` | `<e1→%v1>; <e2→%v2>; %en = enum_make <Rect_idx>, %v1, %v2` |
| `Message::Reset \|:\|` | `%en = enum_make <Reset_idx>`（空记录变体） |
| `Shape::Empty()` | `%en = enum_make <Empty_idx>`（0 个字段） |

在生成 `dict_new` 前完成[键类型检查](language.md#字典键类型)，根据静态类型确定键的比较方式。元组按位置、记录按字段、枚举按变体标签和字段比较。插入时无需为防止键被修改而生成深拷贝。

对键中的每个 `f64` 成员，若两侧均为 NaN 或普通浮点 `eq` 为真，则该成员[等价](language.md#字典键的等价关系)。计算键哈希时可将所有 NaN 映射到同一编码，将正负零映射到同一编码。这一处理只用于计算键哈希，不改变普通浮点比较。

字典字面量按源码顺序逐项生成 `dict_set`。即使键和值都是常量，也要保留[插入顺序](language.md#字典的插入顺序)，使 `dict_advance`、`dict_keys` 和 `dict_values` 的结果一致。

### 区间生成列表

求值 `a..b:s` 或 `a..=b:s` 时，先按[区间步进规则](#循环与跳转)保存端点、检查步长。用 `list_new 0` 创建新的空列表。每当当前值满足边界条件，执行 `list_push %list, %i`，然后推进到下一值。结束时返回 `%list`，方向不符时也返回新建的空列表。赋值、传参和返回均沿用列表句柄的共享规则。

对 `for i in a..b:s { B }` 这类直接遍历，若省去列表不会改变可观察行为，可以用循环体替代逐项追加，省掉 `list_new`、`list_push` 和后续的列表读取。优化仍须保留端点与步长的求值顺序、次数及错误行为。若提前 `break` 会跳过原本应在生成列表时触发的错误，则不能直接套用此优化。遍历已经保存的列表时必须反映此前对列表的修改。

### 访问

| AST | IR |
| --- | --- |
| `p.f` | `<p→%h>; %t = struct_get %h, <field_idx>` |
| `user.id`（记录） | `<user→%r>; %t = record_get %r, <id_idx>` |
| `r.items[0] = 10;`（记录内的列表） | `%v = const_i32 10; <r→%r>; %xs = record_get %r, <items_idx>; %i = const_i32 0; list_set %xs, %i, %v` |
| `t.0` / `t.1` | `<t→%h>; %v = tuple_get %h, <idx>` |
| [`t.0.1`](language.md#元组位置访问) | `<t→%h>; %inner = tuple_get %h, 0; %v = tuple_get %inner, 1` |
| `s[i]`（字符串） | `<s→%h>; <i→%idx>; %c = str_get %h, %idx`（越界触发 `panic`） |
| `a[i]` | `<a→%h>; <i→%idx>; %v = list_get %h, %idx` |
| `d[k]` | `<d→%h>; <k→%key>; %v = dict_get %h, %key`（缺键 panic） |

类型检查器根据接收者区分记录和结构体。记录字段只读，位置由记录类型确定。重新绑定 `var` 声明的记录时使用 `store` 替换整个值。字典的键在运行时求值，写入使用 `dict_set`。

直接读取枚举字段会在类型检查阶段报错。只有解构变体时才生成 `enum_field`。对多变体枚举，先用 `enum_tag` 确认变体，再提取字段用于子模式测试或绑定。

[浅不可变](language.md#浅不可变与共享对象)的复合值保留成员的对象句柄。上例中 `record_get` 取出列表句柄，`list_set` 写入原列表，无需克隆列表或回写记录。对解构得到的列表调用 `push` 时，同样直接向该句柄发出 `list_push`。

## 函数调用

按[参数绑定](language.md#参数绑定)规则，`x: T` 可直接读取 `%arg_x`。对 `var x: T`，在函数入口生成 `%v_x = alloca` 和 `store %v_x, %arg_x`，随后按局部变量生成 `load` 和 `store`。调用者照常传入值或对象句柄，返回时无需回写实参。若 `x` 是列表参数，`x.push(2)` 修改当前句柄指向的列表，`x = [3]` 则把新句柄写入 `%v_x`。

[接收者](language.md#接收者绑定)使用相同的翻译规则。`self` 直接读取 `%arg_self`。`var self` 在入口用 `%arg_self` 初始化局部槽 `%v_self`。`self = other;` 只写入该槽。之后访问字段、调用方法或返回 `self` 时，从槽中加载当前句柄。

| AST | IR |
| --- | --- |
| `f(e1, e2)` | `<e1→%v1>; <e2→%v2>; %r = call @f(%v1, %v2)` |
| `f()` | `%r = call @f()`（或 `call_void` 若返回 `()`） |
| `print(fmt, x)` | `<fmt→%fmt>; <x→%v>; call_void @__builtin_print(%fmt, %v)` |
| `error(fmt, x)` | `<fmt→%fmt>; <x→%v>; call_void @__builtin_error(%fmt, %v)` |
| `Point::new(e1, e2)` | `<e1→%v1>; <e2→%v2>; %r = call @Point__new(%v1, %v2)` |
| `p.norm()` | `<p→%s>; %r = call @Point__norm(%s)`（隐式 `self` 作首参） |
| `p.shift(e1, e2)` | `<p→%s>; <e1→%v1>; <e2→%v2>; call_void @Point__shift(%s, %v1, %v2)` |
| 内建方法 `a.push(x)` | `<a→%h>; <x→%v>; list_push %h, %v`（翻译为对应内建指令，不生成 `call`） |
| 内建方法 `a.pop()` | `<a→%h>; %v = list_pop %h`（空列表触发 `panic`） |
| 内建方法 `s.len()` | `<s→%h>; %n = str_len %h` |
| 内建方法 `xs.clone()`（列表） | `<xs→%h>; %copy = list_clone %h` |
| 内建方法 `d.keys()` | `<d→%h>; %keys = dict_keys %h` |
| 内建方法 `d.values()` | `<d→%h>; %values = dict_values %h` |
| 内建方法 `d.clone()` | `<d→%h>; %copy = dict_clone %h`（保留键顺序） |
| 内建方法 `f.sqrt()` | `<f→%v>; %r = call @__math_sqrt(%v)`（内建函数库） |

类型检查器按接收者类型和方法名查找[内建方法](language.md#内建函数与方法)。命中时使用相应指令或运行时函数，否则查找 `impl` 方法。示例用双下划线连接类型名和方法名。

生成[输出调用](language.md#内建函数与方法)时按源码顺序传递各实参，保留运行时格式化所需的类型信息。由运行时检查格式并写入对应输出流。格式检查必须留在调用所在的控制流路径上，不能把字面量的格式错误提前变成编译错误。`error` 成功输出后继续执行下一条指令。

`list_clone`、`dict_clone`、`dict_keys` 和 `dict_values` 每次执行都创建新的外层容器。按照[浅拷贝规则](language.md#容器的浅拷贝)，无需为嵌套对象生成递归克隆指令。即使源容器未变，也要保留各次调用结果的独立性。`for k in d.keys()` 在进入循环前取一次键列表，再按列表遍历。`for (k, _) in d` 直接遍历字典。

## 语句与块

块内语句按顺序生成指令。若控制流到达块末尾且需要块的值，直接使用尾表达式的结果，无需为块本身分配栈槽。没有尾表达式时生成 `const_unit`。若块只用作语句，仍求值尾表达式并丢弃结果。已由 `return`、`break` 或 `continue` 终止的路径不生成块结果。

| AST | IR |
| --- | --- |
| `{ s; e }`（取值） | `<s→IR>; <e→%t>`（块的结果为 `%t`） |
| `{ e; }`（取值） | `<e→%t>; %u = const_unit`（丢弃 `%t`，块的结果为 `%u`） |
| `{ s1; s2; s3; }` | `<s1→IR>; <s2→IR>; <s3→IR>`（顺序拼接） |
| `return;` | `<退出本函数内的活跃遍历>; ret` |
| `return e;` 或函数体的尾表达式 `e`（返回非单元值） | `<e→%t>; <退出本函数内的活跃遍历>; ret %t` |
| `break;` | `br <enclosing_loop_end>` |
| `continue;` | `br <continue_target>` |
| `e;`（表达式语句） | `<e→%t>`（丢弃 `%t`） |

仅在正常到达函数末尾的路径上生成隐式返回。若尾表达式是 `if` 或 `match`，在分支汇合后返回结果。若所有分支都已返回，则不追加 `ret`。返回 `()` 时，先求值返回表达式（若有），再生成无操作数的 `ret`。

## 控制流

`if` 取值时按[短路求值](#短路求值)生成分支。提前返回或跳出当前分支的路径不写结果槽，也不跳到汇合点。若所有路径都提前离开，省去汇合块和结果读取。

每个 `elif` 生成一个条件测试块。前一个条件为假时才跳到这个测试块。所有选中的分支共用同一个结果槽和汇合点。最后一个条件为假时跳到 `else` 块，若省略了 `else`，则直接跳到汇合点。若需要 `()` 类型的结果，在汇合点生成 `const_unit` 即可。

下表中的 `if` 只用于执行语句，省去结果槽，并假定分支体正常执行到末尾。

| AST | IR |
| --- | --- |
| `if c { A } else { B }` | `<c→%t>; br_cond %t, L_t, L_f;`<br>`L_t: <A→IR>; br L_end;`<br>`L_f: <B→IR>; br L_end;`<br>`L_end:` |
| `if c { A }`（无 else） | `<c→%t>; br_cond %t, L_t, L_end;`<br>`L_t: <A→IR>; br L_end;`<br>`L_end:` |
| `while c { B }` | `L_head: <c→%t>; br_cond %t, L_body, L_end;`<br>`L_body: <B→IR>; br L_head;`<br>`L_end:` |
| `loop { B }` | `L_head: <B→IR>; br L_head;`<br>（`break` 跳到 `L_end`，需在上下文登记） |

### 循环与跳转

为每层循环记录一对跳转目标。`break` 跳到最内层循环的 `L_end`。`for-in` 的 `continue` 与循环体正常结束都跳到 `L_step`，推进一次迭代后再判断是否继续。表中两行区间循环展示[省去中间列表](#区间生成列表)后的翻译。

| 循环 | 进入循环前 | 继续条件 | `continue` 目标 |
| --- | --- | --- | --- |
| `while c { B }` | 无 | 每次求值 `c` | `L_head`，重新判断条件 |
| `loop { B }` | 无 | 无条件进入循环体 | `L_head`，重新执行循环体 |
| `for i in a..b:s { B }` | 保存起点、终点和步长 | 正步长用 `lt %i, %end`，负步长用 `gt %i, %end` | `L_step`，按保存的步长推进 |
| `for i in a..=b:s { B }` | 同上 | 正步长用 `le %i, %end`，负步长用 `ge %i, %end` | 同上 |
| `for x in xs { B }` | 保存列表和 `list_len`，索引从 0 开始 | `lt %i, %len` | `L_step`，递增索引 |
| `for c in s { B }` | 保存字符串和 `str_len`，索引从 0 开始 | `lt %i, %len` | `L_step`，递增索引 |
| `for (k, v) in d { B }` | 求值 `d` 一次，执行 `%it = dict_iter %d` | `%ok = dict_advance %it` | `L_step`，与 `L_head` 共用同一推进块 |

区间生成列表和直接遍历共用以下步进规则。

1. 若编译期能确定步长为零，报告编译错误。否则在进入循环前依次求值 `a`、`b`、`s`，分别保存为 `%start`、`%end`、`%step`。省略步长时使用常量 `1`。
2. 动态步长先与零比较。为零时跳到以 `panic <msg_idx>` 结束的错误块。非零时保存方向，用 `%start` 初始化内部计数器。
3. `L_head` 读取当前值 `%i`，按表中条件决定继续或退出。条件成立时，生成列表的路径将 `%i` 追加到列表，优化后的遍历路径将 `%i` 绑定到模式并执行循环体。方向不符时首次测试即退出。
4. `L_step` 使用保存的 `%step`。整数区间先按数学整数计算剩余距离，递增时为 `end - i`，递减时为 `i - end`。闭区间仅在步长绝对值小于等于剩余距离时继续，半开区间要求严格小于。条件不满足就跳到 `L_end`。只有通过检查才计算 `i + step`，然后回到 `L_head`。

距离与步长绝对值的比较可在后端用更宽的整数实现，也可用同位宽无符号差值和无符号幅度。须能处理两端分别为有符号最小值和最大值的情形，以及步长本身等于最小值的情形。避免用同位宽有符号减法、对最小值直接取负或把闭区间终点改成 `end + 1`。

列表和字符串循环按[声明的解构规则](#声明与赋值)初始化本轮绑定。循环内部更新索引，循环体不能给模式绑定重新赋值。

- `for c in s` 每轮用 `%c = str_get %s, %i` 读取一个 Unicode 标量值。索引每轮加一，直到达到 `str_len` 返回的标量值个数。采用变长编码的实现可顺序解码，避免每轮从头扫描。
- `for (x, y) in pairs` 每轮用 `list_get` 加载一个元组，再用 `tuple_get %pair, 0` 和 `tuple_get %pair, 1` 取出元素，分别写入 `x` 和 `y` 的槽位。
- `for |id, name| in users` 每轮用 `list_get` 加载一条记录，再按字段位置用 `record_get` 读取 `id` 和 `name`。循环推进的是列表索引，每条记录只执行一次循环体。

字典循环首次进入、循环体正常结束和 `continue` 都跳到同一个推进块，每次只执行一次 `dict_advance`。返回 `false` 时跳到 `L_end`。成功后用 `%pair = dict_entry %it` 取得当前键值对，无需生成键列表或再次按键查找。

- `for entry in d` 直接将 `%pair` 写入 `entry` 的槽位。
- `for (k, v) in d` 按元组模式解构 `%pair`，位置 0 为键，位置 1 为值。`for (_, v) in d` 只需读取位置 1。

### 遍历期间的修改检查

对列表和字典，保存迭代源求值所得的句柄 `%h`，在首次测试前执行一次 `iter_enter %h`。即使原变量被重新绑定，退出时仍使用保存的句柄。字符串和已省去中间列表的区间循环无需登记。

- 正常耗尽和 `break` 共用该循环的 `L_end`，在块首执行一次 `iter_leave %h`。空容器也走这条路径。
- `continue` 跳到 `L_step`，保留当前登记。嵌套遍历同一容器时每层分别登记和退出。
- `return` 先求值返回表达式，再由内向外为本次函数调用中仍然活跃的每层遍历生成 `iter_leave`，随后执行 `ret`。调用者的遍历保持活跃。

增删检查由[运行时指令](ir.md#运行时支持)执行。即使通过别名或调用其他函数修改容器，也会检查同一个计数。`list_set` 写入有效位置时不检查遍历计数。`dict_set` 先查找键，已有键直接更新值并保留位置，只有插入新键才检查计数。

每轮进入循环体前执行 `list_get` 或 `dict_entry`，再把结果写入本轮的绑定槽。即使后续写入替换了当前位置的值，也不回写绑定槽。若循环体可能通过别名修改未访问的元素，不能把后续轮次的读取提前到修改之前。

## 模式匹配

`match` 的被匹配表达式只求值一次。按源码顺序测试每个模式，成功后先绑定变量，再求值守卫。模式不匹配或守卫为假时继续下一分支。无守卫的兜底分支可以省去测试。

按绑定分配栈槽。即使模式中的名字遮蔽了外层变量，也要写入新槽，保留外层变量的值。`_x` 按普通绑定处理，`_` 无需分配槽位或生成 `store`。

取值时在函数入口分配一个结果槽 `%tmp_r`。下例只有一个带守卫的分支。模式不匹配或守卫为假都会跳到 `L_no_match`，其中 `<msg_idx>` 指向常量池中的匹配失败消息。

```text
    <e→%scrut>
    <测试模式→%ok>
    br_cond %ok, L_bind, L_no_match
L_bind:
    <解构并绑定>
    <守卫→%cond>
    br_cond %cond, L_body, L_no_match
L_body:
    <分支体→%v>
    store %tmp_r, %v
    br L_end
L_no_match:
    panic <msg_idx>
L_end:
    %r = load %tmp_r
```

有后续分支时，测试失败就转入下一分支，直到所有分支都失败才执行 `panic`。无守卫的兜底分支可以省去未命中路径。空分支列表直接在被匹配表达式求值后执行 `panic`。

`panic` 没有后继，不会进入 `L_end`。提前执行 `return`、`break` 或 `continue` 的路径也不写结果槽或跳到汇合点。若所有路径都提前退出，则省去结果槽和汇合块。丢弃结果时只省去结果槽及其读写，仍须保留可能触发 `panic` 的未命中路径。

| 模式 | 测试 IR | 绑定 IR |
| --- | --- | --- |
| `_` | 无测试（恒真） | 无绑定 |
| `x`（变量） | 无测试 | `store %v_x, %scrut` |
| `0` / `"a"` / `true`（字面量） | `%t = eq %scrut, const_<T> <lit>` | 无 |
| `-1`（匹配 `i32`） | `%lit = const_i32 -1; %ok = eq %scrut, %lit` | 无 |
| `Shape::Circle(r,)` | `%tag = enum_tag %scrut; %ok = eq %tag, <Circle_idx>` | `%v = enum_field %scrut, 0; store %v_r, %v` |
| `Shape::Rect \|w, h\|` | `%tag = enum_tag %scrut; %ok = eq %tag, <Rect_idx>` | `%v0 = enum_field %scrut, 0; store %v_w, %v0; %v1 = enum_field %scrut, 1; store %v_h, %v1` |
| `Message::Reset \|:\|` | `%tag = enum_tag %scrut; %ok = eq %tag, <Reset_idx>` | 无 |
| `Shape::Empty()` | `%tag = enum_tag %scrut; %ok = eq %tag, <Empty_idx>` | 无 |
| `(v,)`（单元素元组） | 无测试 | `%t0 = tuple_get %scrut, 0; store %v_v, %t0` |
| `(a, b)`（元组） | 无测试 | `%t0 = tuple_get %scrut, 0; store %v_a, %t0; %t1 = tuple_get %scrut, 1; store %v_b, %t1` |
| `\|:\|`（空记录） | 无测试 | 无绑定 |
| `\|x: a, y: _\|`（记录） | 无测试 | `%v = record_get %scrut, <x_idx>; store %v_a, %v` |
| 带守卫 `pat if cond` | 先测 `pat`，再求 `cond` 为 `bool`，两者都真才进块 | 绑定来自 `pat` |

## 完整示例

[语言指南中的求和程序](language.md#第一个程序)把列表 `[1, 2, 3]` 传给 `sum_list`，打印返回值 `6`。`sum_list` 的尾表达式 `total` 在 `L_end` 中翻译为一次 `load` 和一条 `ret %result`，与显式写 `return total;` 产生相同的 IR。下面假设常量池下标 `0` 存放格式串 `"{}"`。

```text
func sum_list(xs: Value) -> Value {
L_entry:
    %v_total = alloca
    %v_x = alloca
    %v_idx = alloca
    %zero = const_i32 0
    %one = const_i32 1
    store %v_total, %zero
    store %v_idx, %zero
    iter_enter %arg_xs
    %len = list_len %arg_xs
    br L_head
L_head:
    %i = load %v_idx
    %cond = lt %i, %len
    br_cond %cond, L_body, L_end
L_body:
    %element = list_get %arg_xs, %i
    store %v_x, %element
    %total = load %v_total
    %x = load %v_x
    %sum = add %total, %x
    store %v_total, %sum
    br L_step
L_step:
    %next = add %i, %one
    store %v_idx, %next
    br L_head
L_end:
    iter_leave %arg_xs
    %result = load %v_total
    ret %result
}

func main() -> () {
L_entry:
    %v_a = alloca
    %v_s = alloca
    %list = list_new 3
    %t1 = const_i32 1
    list_push %list, %t1
    %t2 = const_i32 2
    list_push %list, %t2
    %t3 = const_i32 3
    list_push %list, %t3
    store %v_a, %list

    %a = load %v_a
    %s = call @sum_list(%a)
    store %v_s, %s
    %fmt = const_str 0
    %value = load %v_s
    call_void @__builtin_print(%fmt, %value)
    ret
}
```

`main` 先用 `list_new 3` 预留容量，再依次追加元素。`sum_list` 通过 `%arg_xs` 直接使用传入的列表句柄，循环只修改累加器和局部槽位。
