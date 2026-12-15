# 从 AST 到 IR

[首页](../README.md) · [语言指南](language.md) · [IR 指令集](ir.md)

以下规则描述如何将完成名称绑定和类型检查的 AST 翻译为三地址码。`<e→%t>` 表示生成表达式 `e` 的求值指令，结果记为 `%t`。`slot(x)` 表示变量 `x` 的栈槽。每次展开规则都要分配新的临时值和标签。表内分号分隔多条指令。

## 声明与赋值

`alloca` 统一放在函数入口，`store` 保留在声明或赋值发生的位置。`let` 和 `var` 的区别由类型检查器处理。

| AST | IR | 说明 |
| --- | --- | --- |
| `let x = e;` | `%v_x = alloca; <e→%t>; store %v_x, %t` | 类型标注不额外生成指令 |
| `var x = e;` | 同上 | 允许重新绑定 |
| `x = e;` | `<e→%t>; store slot(x), %t` | 赋值 |
| `x += e;` | `<e→%t>; %t2 = load slot(x); %t3 = add %t2, %t; store slot(x), %t3` | 复合赋值展开 |
| `x -= e;` | 类似 `+=`，用 `sub` | `*=`、`/=`、`%=` 分别使用 `mul`、`div`、`mod` |
| `p.f = e;` | `<e→%t>; <p→%h>; struct_set %h, <field_idx>, %t` | 字段赋值 |
| `a[i] = e;` | `<e→%v>; <a→%h>; <i→%idx>; list_set %h, %idx, %v` | 列表索引赋值 |
| `d[k] = e;` | `<e→%v>; <d→%h>; <k→%key>; dict_set %h, %key, %v` | 字典赋值 |

## 表达式求值

| AST | IR | 说明 |
| --- | --- | --- |
| `42`（整数字面量） | `%t = const_i32 42` | 此处假设类型为 `i32` |
| `3.14` | `%t = const_f64 3.14` | |
| `"hi"` | `%t = const_str <idx>` | 常量池登记 |
| `'a'` | `%t = const_char 97` | |
| `true` | `%t = const_bool 1` | |
| `x`（变量引用） | `%t = load slot(x)` | |
| `a + b` | `<a→%t1>; <b→%t2>; %t = add %t1, %t2` | 其余二元运算类似 |
| `-a` | `<a→%t>; %t2 = neg %t` | |
| `!a` | `<a→%t>; %t2 = not %t` | |
| `a == b` | `<a→%t1>; <b→%t2>; %t = eq %t1, %t2` | |
| `x as i64` | `<x→%t>; %t2 = cast_i64 %t` | 按目标类型选 cast 指令 |
| `(e)` | `<e→%t>`（无额外指令） | 分组 |

### 短路求值

逻辑短路和 `if` 取值共用同一种控制流。每个条件至多求值一次，正常到达汇合点的分支把结果写到函数入口分配的 `%tmp_r`，汇合后再读取。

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
| `Point { x: e1, y: e2 }` | `<e1→%v1>; <e2→%v2>; %p = struct_new %v1, %v2`（字段按结构体声明顺序） |
| `Shape::Circle(e)` | `<e→%v>; %en = enum_make <Circle_idx>, %v` |
| `Shape::Rect { w: e1, h: e2 }` | `<e1→%v1>; <e2→%v2>; %en = enum_make <Rect_idx>, %v1, %v2` |
| `Shape::Empty` | `%en = enum_make <Empty_idx>`（0 个字段） |

### 访问

| AST | IR |
| --- | --- |
| `p.f` | `<p→%h>; %t = struct_get %h, <field_idx>` |
| `t.0` / `t.1` | `<t→%h>; %v = tuple_get %h, <idx>` |
| `a[i]` | `<a→%h>; <i→%idx>; %v = list_get %h, %idx` |
| `d[k]` | `<d→%h>; <k→%key>; %v = dict_get %h, %key`（缺键 panic） |
| `e.field`（match 外） | 建议先用 `match` 解构，见[待定设计](development.md#待定设计) |

## 函数调用

| AST | IR |
| --- | --- |
| `f(e1, e2)` | `<e1→%v1>; <e2→%v2>; %r = call @f(%v1, %v2)` |
| `f()` | `%r = call @f()`（或 `call_void` 若返回 `()`） |
| `Point::new(e1, e2)` | `<e1→%v1>; <e2→%v2>; %r = call @Point__new(%v1, %v2)` |
| `p.norm()` | `<p→%s>; %r = call @Point__norm(%s)`（隐式 `self` 作首参） |
| `p.shift(e1, e2)` | `<p→%s>; <e1→%v1>; <e2→%v2>; call_void @Point__shift(%s, %v1, %v2)` |
| 内建方法 `a.push(x)` | `<a→%h>; <x→%v>; list_push %h, %v`（翻译为对应内建指令，不生成 `call`） |
| 内建方法 `s.len()` | `<s→%h>; %n = str_len %h` |
| 内建方法 `f.sqrt()` | `<f→%v>; %r = call @__math_sqrt(%v)`（内建函数库） |

类型检查器按接收者类型和方法名查找[内建方法](language.md#内建函数与方法)。命中时使用相应指令或运行时函数，否则查找 `impl` 方法。示例用双下划线连接类型名和方法名。

## 语句与块

块内语句按顺序生成指令。若控制流到达块末尾且需要块的值，直接使用尾表达式的结果，无需为块本身分配栈槽。没有尾表达式时生成 `const_unit`。若块只用作语句，仍求值尾表达式并丢弃结果。已由 `return`、`break` 或 `continue` 终止的路径不生成块结果。

| AST | IR |
| --- | --- |
| `{ s; e }`（取值） | `<s→IR>; <e→%t>`（块的结果为 `%t`） |
| `{ e; }`（取值） | `<e→%t>; %u = const_unit`（丢弃 `%t`，块的结果为 `%u`） |
| `{ s1; s2; s3; }` | `<s1→IR>; <s2→IR>; <s3→IR>`（顺序拼接） |
| `return;` | `ret` |
| `return e;` 或函数体的尾表达式 `e`（返回非单元值） | `<e→%t>; ret %t` |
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

为每层循环记录一对跳转目标。`break` 跳到最内层循环的 `L_end`。`continue` 跳到该循环的下一步，计数和迭代循环都需要先执行更新。

| 循环 | 进入循环前 | 继续条件 | `continue` 目标 |
| --- | --- | --- | --- |
| `while c { B }` | 无 | 每次求值 `c` | `L_head`，重新判断条件 |
| `loop { B }` | 无 | 无条件进入循环体 | `L_head`，重新执行循环体 |
| `for (init; cond; step) { B }` | 执行一次 `init` | 求值 `cond`，省略时恒真 | `L_step`，执行 `step` |
| `for i in 0..n { B }` | 保存上界，初始化 `i = 0` | `lt %i, %n` | `L_step`，递增 `i` |
| `for i in 0..=n { B }` | 同上 | `le %i, %n` | `L_step`，递增 `i` |
| `for x in xs { B }` | 保存列表和 `list_len`，索引从 0 开始 | `lt %i, %len` | `L_step`，递增索引 |

列表循环在每轮进入循环体时执行 `list_get`，把元素存入绑定对应的槽位。其他候选迭代形式沿用这个流程，支持范围见[待定设计](development.md#待定设计)。

- `for c in s` 使用 `str_len` 和 `str_get`，元素类型为 `char`。
- `for k in d` 先用 `dict_keys` 取得列表，再按列表遍历。
- `for (x, y) in pairs` 先加载元组，用 `tuple_get %pair, 0` 和 `tuple_get %pair, 1` 取出元素，分别写入 `x` 和 `y` 的槽位。

## 模式匹配

`match` 的被匹配表达式只求值一次。按源码顺序测试每个模式，成功后先绑定变量，再求值守卫。模式不匹配或守卫为假时继续下一分支。无守卫的兜底分支可以省去测试。

取值时在函数入口分配一个结果槽 `%tmp_r`。下例展示一个带守卫的分支和最后的兜底分支，两者都能正常结束。

```text
    <e→%scrut>
    <测试模式→%ok>
    br_cond %ok, L_bind, L_next
L_bind:
    <解构并绑定>
    <守卫→%cond>
    br_cond %cond, L_body, L_next
L_body:
    <分支体→%v>
    store %tmp_r, %v
    br L_end
L_next:
    <兜底分支体→%fallback>
    store %tmp_r, %fallback
    br L_end
L_end:
    %r = load %tmp_r
```

提前执行 `return`、`break` 或 `continue` 的路径不写结果槽，也不跳到汇合点。若所有路径都提前退出，则省去结果槽和汇合块。独立使用且丢弃结果时，只省去结果槽及其读写，保留模式测试、守卫和分支体的求值。

| 模式 | 测试 IR | 绑定 IR |
| --- | --- | --- |
| `_` | 无测试（恒真） | 无绑定 |
| `x`（变量） | 无测试 | `store %v_x, %scrut` |
| `0` / `"a"` / `true`（字面量） | `%t = eq %scrut, const_<T> <lit>` | 无 |
| `Shape::Circle(r)` | `%tag = enum_tag %scrut; %ok = eq %tag, <Circle_idx>` | `%v = enum_field %scrut, 0; store %v_r, %v` |
| `Shape::Rect { w, h }` | `%tag = enum_tag %scrut; %ok = eq %tag, <Rect_idx>` | `%v0 = enum_field %scrut, 0; store %v_w, %v0; %v1 = enum_field %scrut, 1; store %v_h, %v1` |
| `Shape::Empty` | `%tag = enum_tag %scrut; %ok = eq %tag, <Empty_idx>` | 无 |
| `(v,)`（单元素元组） | 无测试 | `%t0 = tuple_get %scrut, 0; store %v_v, %t0` |
| `(a, b)`（元组） | 无测试 | `%t0 = tuple_get %scrut, 0; store %v_a, %t0; %t1 = tuple_get %scrut, 1; store %v_b, %t1` |
| `P1 \| P2`（或模式） | 分别测试，任一为真即匹配 | 按匹配成功的分支绑定 |
| 带守卫 `pat if cond` | 先测 `pat`，再求 `cond` 为 `bool`，两者都真才进块 | 绑定来自 `pat` |

类型检查器验证所有取值的 `match` 和所有枚举匹配的穷尽性，保证没有路径会读取未写入的结果槽。无守卫的通配符或变量绑定可以覆盖剩余情况。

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
    call_void @__builtin_println(%fmt, %value)
    ret
}
```

`main` 先用 `list_new 3` 预留容量，再依次追加元素。`sum_list` 通过 `%arg_xs` 直接使用传入的列表句柄，循环只修改累加器和局部槽位。
