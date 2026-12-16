# GibCC IR 指令集

[首页](../README.md) · [从 AST 到 IR](lowering.md) · [完整示例](lowering.md#完整示例)

GibCC 为 Gibberish 程序设计的中间表示（IR）采用非 SSA 的三地址码。局部变量放在栈槽里，读写分别使用 `load` 和 `store`。短路表达式、`if` 或 `match` 需要合并结果时，正常到达汇合点的分支写入同一槽位，汇合后再读取，无需 `phi` 节点。

## 操作数

| IR 类型 | 用途 | 大小 |
| --- | --- | --- |
| `Value` | 通用值槽（标量或句柄） | 8 字节 |
| `Slot` | 局部变量栈槽 | 8 字节 |
| `Label` | 基本块标签 | — |
| `FuncRef` | 函数引用 | — |
| `Const` | 编译期常量 | — |

类型检查后，标量和对象句柄统一放入 8 字节的 `Value`。容器的类型参数在 IR 中擦除，例如 `list<i32>` 和 `list<str>` 都用 `List` 句柄表示。下表中的 `bool`、`char` 等说明值的含义。

## 程序结构

```ebnf
IRProgram   ::= Function*
Function    ::= "func" Ident "(" ParamList? ")" ("->" IRType)? "{" Block* "}"
Block       ::= "L" Ident ":" Instruction*
```

每个函数有独立的基本块。`%t` 表示临时值，`%v_x` 表示局部变量 `x` 的栈槽，`@f` 是被调用的函数。尖括号内的 `<imm>`、`<idx>` 等表示立即数或索引。

`%arg_x` 表示参数 `x` 的传入值，`%arg_self` 表示方法收到的首个实参。[普通参数](language.md#参数绑定)和[接收者](language.md#接收者绑定)的 `var` 修饰只影响被调用函数内部的局部绑定，IR 函数签名和调用指令保持不变。

## 指令表

### 常量与算术

| 指令 | 说明 | 结果 |
| --- | --- | --- |
| `%t = const_i32 <imm>` | 32 位整数常量 | `Value` |
| `%t = const_u32 <imm>` | 32 位无符号整数常量 | `Value` |
| `%t = const_i64 <imm>` | 64 位整数常量 | `Value` |
| `%t = const_f64 <imm>` | 浮点常量 | `Value` |
| `%t = const_bool <imm>` | 布尔常量 | `Value` |
| `%t = const_char <imm>` | 字符常量，立即数为 Unicode 标量值 | `Value` |
| `%t = const_unit` | 单元值 | `Value` |
| `%t = const_str <idx>` | 字符串常量（常量池下标） | `Str` 句柄 |
| `%t = add %a, %b` | 加法（操作数类型一致） | `Value` |
| `%t = sub %a, %b` | 减法 | `Value` |
| `%t = mul %a, %b` | 乘法 | `Value` |
| `%t = div %a, %b` | 除法 | `Value` |
| `%t = mod %a, %b` | 取模 | `Value` |
| `%t = neg %a` | 取负 | `Value` |
| `%t = not %a` | 逻辑非 | `Value` |
| `%t = eq %a, %b` | 同类型值按[内容比较](language.md#相等比较)，递归时跳过[已比较过的对象对](language.md#循环引用与共享)所在的分支 | `bool` |
| `%t = neq %a, %b` | 对 `eq` 的结果取反 | `bool` |
| `%t = lt %a, %b` | 小于 → `bool` | `bool` |
| `%t = le %a, %b` | 小于等于 | `bool` |
| `%t = gt %a, %b` | 大于 | `bool` |
| `%t = ge %a, %b` | 大于等于 | `bool` |
| `%t = cast_i64 %a` | 整型扩展/截断 | `Value` |
| `%t = cast_f64 %a` | 整数到浮点 | `Value` |
| `%t = cast_i32 %a` | 浮点到整数（截断） | `Value` |

整数算术指令保留静态类型的位宽和符号信息。`add`、`sub`、`mul`、`neg`、`div` 的数学结果超出该类型范围时触发[溢出错误](language.md#整数溢出)。整数 `div` 和 `mod` 的除数为零时触发 `panic`。区间的内部计数器须先通过[步进检查](lowering.md#循环与跳转)，再执行加法。

### 变量（栈槽）

| 指令 | 说明 |
| --- | --- |
| `%v_x = alloca` | 分配局部变量槽（函数入口统一提升） |
| `store %v_x, %t` | 写入变量槽 |
| `%t = load %v_x` | 读取变量槽 |

### 控制流

| 指令 | 说明 |
| --- | --- |
| `br L` | 无条件跳转 |
| `br_cond %c, L_true, L_false` | 条件跳转（`%c` 必须是 `bool`） |
| `ret %t` | 返回 `%t` |
| `ret` | 无返回值返回 |
| `%t = call @fn(args...)` | 函数调用，结果存 `%t` |
| `call_void @fn(args...)` | 无返回值函数调用 |

### 字符串操作

| 指令 | 说明 |
| --- | --- |
| `%s = str_lit <idx>` | 常量池字符串引用 |
| `%s = str_concat %a, %b` | 拼接 |
| `%n = str_len %s` | Unicode 标量值个数（`i32`） |
| `%c = str_get %s, %i` | 按从零开始的标量值下标读取 `char`，越界触发 `panic` |
| `%b = str_contains %s, %sub` | 子串判断 |
| `%l = str_split %s, %sep` | 分割 → `list<str>` |

### 列表操作

| 指令 | 说明 |
| --- | --- |
| `%l = list_new %cap` | 创建空列表（预分配容量） |
| `%l = list_from %v0, %v1, ...` | 字面量构造（可选指令） |
| `list_push %l, %v` | 追加 |
| `%v = list_pop %l` | 弹出并返回末尾元素，空列表触发 `panic` |
| `list_insert %l, %i, %v` | 位置插入 |
| `%v = list_remove %l, %i` | 位置删除并返回 |
| `%v = list_get %l, %i` | 索引读（越界 panic） |
| `list_set %l, %i, %v` | 替换有效下标处的元素，遍历期间也允许 |
| `%n = list_len %l` | 长度 |
| `%b = list_contains %l, %v` | 元素存在性 |
| `%l2 = list_clone %l` | 浅拷贝 |

### 字典操作

字典操作和字典 `eq` 按同一套[键等价规则](language.md#字典键的等价关系)匹配键。若底层采用哈希表，等价键必须产生相同的哈希值，包括含不同 NaN 位模式或不同符号零的等价复合键。哈希冲突时仍须检查键是否等价。对应值的比较使用普通 `eq`。

| 指令 | 说明 |
| --- | --- |
| `%d = dict_new` | 创建空字典 |
| `dict_set %d, %k, %v` | 已有键原位更新，新键通过遍历检查后追加到末尾 |
| `%v = dict_get %d, %k` | 按键读（缺键 panic） |
| `%b = dict_contains %d, %k` | 键存在性 |
| `dict_remove %d, %k` | 删除键并保留其余键的相对顺序，重插时按新键处理 |
| `%n = dict_len %d` | 键值对数量 |
| `%it = dict_iter %d` | 创建独立的遍历状态，初始位置在第一项之前 |
| `%ok = dict_advance %it` | 按插入顺序推进到下一项，成功返回 `true`，遍历结束返回 `false` |
| `%pair = dict_entry %it` | 推进成功后读取当前键及其最新值，返回 `(K, V)`，不移动位置 |
| `%l = dict_keys %d` | 按键的插入顺序将全部键收集到新建的 `list<K>` |
| `%l = dict_values %d` | 按键的插入顺序将对应值收集到新建的 `list<V>`，保留重复值 |
| `%d2 = dict_clone %d` | 浅拷贝，保留原字典的键顺序 |

`list_clone`、`dict_clone`、`dict_keys` 和 `dict_values` 按[浅拷贝规则](language.md#容器的浅拷贝)创建外层容器，逐项复制 `Value`。对象句柄保持不变，重复引用仍指向同一对象。新容器的活跃遍历计数为零，共享对象的计数保持不变。

### 元组 / 记录 / 结构体 / 枚举

| 指令 | 说明 |
| --- | --- |
| `%t = tuple_new %v0, ...` | 用一个或多个值构造元组 |
| `%v = tuple_get %t, <idx>` | [元组位置访问](language.md#元组位置访问)，`idx` 从零开始，编译期检查范围。连续访问每层使用一条指令 |
| `%r = record_new` | 构造空记录 |
| `%r = record_new %v0, ...` | 按记录类型确定的字段位置构造非空记录 |
| `%v = record_get %r, <idx>` | 读取记录字段，编译期由字段名确定位置 |
| `%p = struct_new %v0, %v1, ...` | 构造结构体（字段按声明顺序） |
| `%v = struct_get %p, <idx>` | 读字段 |
| `struct_set %p, <idx>, %v` | 写字段 |
| `%e = enum_make <vidx>` | 构造零字段变体，只提供变体序号 |
| `%e = enum_make <vidx>, %v0, ...` | 构造带字段的变体，按声明顺序传入字段值 |
| `%tag = enum_tag %e` | 取变体序号（`i32`） |
| `%v = enum_field %e, <idx>` | 解构已确定的变体，按编译期常量 `idx` 读取字段。变体由静态类型或标签测试确定 |

记录没有字段写入指令。枚举的具名字段按记录的字段规则确定位置，构造和解构仍使用 `enum_make` 和 `enum_field`。

对[共享对象](language.md#浅不可变与共享对象)，`tuple_new`、`record_new` 和 `enum_make` 保存传入的对象句柄。`tuple_get`、`record_get` 和 `enum_field` 返回同一对象的句柄。通过该句柄修改对象后，其余引用也能观察到变化。

### 运行时支持

| 指令 | 说明 |
| --- | --- |
| `iter_enter %h` | 将列表或字典对象的活跃遍历计数加一 |
| `iter_leave %h` | 结束一层遍历，将同一对象的计数减一 |
| `panic <msg_idx>` | 触发运行时错误并终止执行，当前基本块没有后继（如整数溢出、越界、除零、缺键、`match` 未命中） |
| `assert %cond` | 断言失败 panic |

新建容器的计数为零，克隆不复制活跃遍历计数。`dict_iter` 只创建游标，计数由 `iter_enter` 和 `iter_leave` 维护。执行 `list_push`、`list_insert`、`list_pop`、`list_remove`、`dict_set` 或 `dict_remove` 时，若操作会改变列表长度或字典键集合，运行时须先检查目标对象的计数。计数非零时触发 `panic`，容器保持原状。

整数常量的类型在类型检查阶段确定。当前指令表尚未单列部分标量转换的指令。

## 生成约定

1. **常量池**　登记字符串字面量，`const_str <idx>` 按下标引用字符串。指令表还列出了 `str_lit`，示例统一写作 `const_str`。
2. **栈槽**　函数入口统一分配局部绑定、迭代器索引和临时结果的槽位。初始化时才写入初值。
3. **名称**　`fresh_label()` 分配唯一的 `L_xxx` 标签，`fresh_temp()` 分配唯一的 `%tN` 临时值。
4. **内建函数**　将 `print` 和 `error` 分别映射到 `@__builtin_print` 和 `@__builtin_error`，使用标准输出和标准错误。两者都在运行时检查格式，格式错误触发 `panic`。成功输出后正常返回。调用约定见[函数调用](lowering.md#函数调用)。
5. **模式匹配**　按分支顺序生成模式测试、守卫和跳转。[未命中路径](lowering.md#模式匹配)以 `panic` 结束。只有写入结果槽的路径才能跳到读取该槽的汇合块。
