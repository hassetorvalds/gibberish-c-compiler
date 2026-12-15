# GibCC IR 指令集

[首页](../README.md) · [从 AST 到 IR](lowering.md) · [完整示例](lowering.md#完整示例)

新版中间表示（IR）采用非 SSA 的三地址码。局部变量放在栈槽里，读写分别使用 `load` 和 `store`。短路表达式、`if` 或 `match` 需要合并结果时，正常到达汇合点的分支写入同一槽位，汇合后再读取，无需 `phi` 节点。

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
IRProgram   ::= GlobalConst* Function*
GlobalConst ::= "global" Ident "=" ConstValue ";"
Function    ::= "func" Ident "(" ParamList? ")" ("->" IRType)? "{" Block* "}"
Block       ::= "L" Ident ":" Instruction*
```

每个函数有独立的基本块。`%t` 表示临时值，`%v_x` 表示局部变量 `x` 的栈槽，`@f` 是被调用的函数。尖括号内的 `<imm>`、`<idx>` 等表示立即数或索引。

## 指令表

### 常量与算术

| 指令 | 说明 | 结果 |
| --- | --- | --- |
| `%t = const_i32 <imm>` | 32 位整数常量 | `Value` |
| `%t = const_i64 <imm>` | 64 位整数常量 | `Value` |
| `%t = const_f64 <imm>` | 浮点常量 | `Value` |
| `%t = const_bool <imm>` | 布尔常量 | `Value` |
| `%t = const_char <imm>` | 字符常量 | `Value` |
| `%t = const_unit` | 单元值 | `Value` |
| `%t = const_str <idx>` | 字符串常量（常量池下标） | `Str` 句柄 |
| `%t = add %a, %b` | 加法（操作数类型一致） | `Value` |
| `%t = sub %a, %b` | 减法 | `Value` |
| `%t = mul %a, %b` | 乘法 | `Value` |
| `%t = div %a, %b` | 除法 | `Value` |
| `%t = mod %a, %b` | 取模 | `Value` |
| `%t = neg %a` | 取负 | `Value` |
| `%t = not %a` | 逻辑非 | `Value` |
| `%t = eq %a, %b` | 相等 → `bool` | `bool` |
| `%t = neq %a, %b` | 不等 → `bool` | `bool` |
| `%t = lt %a, %b` | 小于 → `bool` | `bool` |
| `%t = le %a, %b` | 小于等于 | `bool` |
| `%t = gt %a, %b` | 大于 | `bool` |
| `%t = ge %a, %b` | 大于等于 | `bool` |
| `%t = cast_i64 %a` | 整型扩展/截断 | `Value` |
| `%t = cast_f64 %a` | 整数到浮点 | `Value` |
| `%t = cast_i32 %a` | 浮点到整数（截断） | `Value` |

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
| `%n = str_len %s` | 长度（`i32`） |
| `%c = str_get %s, %i` | 索引取字符（`char`） |
| `%b = str_contains %s, %sub` | 子串判断 |
| `%l = str_split %s, %sep` | 分割 → `list<str>` |

### 列表操作

| 指令 | 说明 |
| --- | --- |
| `%l = list_new %cap` | 创建空列表（预分配容量） |
| `%l = list_from %v0, %v1, ...` | 字面量构造（可选指令） |
| `list_push %l, %v` | 追加 |
| `%v = list_pop %l` | 弹出末尾 |
| `list_insert %l, %i, %v` | 位置插入 |
| `%v = list_remove %l, %i` | 位置删除并返回 |
| `%v = list_get %l, %i` | 索引读（越界 panic） |
| `list_set %l, %i, %v` | 索引写 |
| `%n = list_len %l` | 长度 |
| `%b = list_contains %l, %v` | 元素存在性 |
| `%l2 = list_clone %l` | 浅拷贝 |

### 字典操作

| 指令 | 说明 |
| --- | --- |
| `%d = dict_new` | 创建空字典 |
| `dict_set %d, %k, %v` | 设置键值 |
| `%v = dict_get %d, %k` | 按键读（缺键 panic） |
| `%b = dict_contains %d, %k` | 键存在性 |
| `dict_remove %d, %k` | 删除键 |
| `%n = dict_len %d` | 键值对数量 |
| `%l = dict_keys %d` | 全部键 → `list<K>` |
| `%l = dict_values %d` | 全部值 → `list<V>` |
| `%d2 = dict_clone %d` | 浅拷贝 |

### 元组 / 结构体 / 枚举

| 指令 | 说明 |
| --- | --- |
| `%t = tuple_new %v0, ...` | 用一个或多个值构造元组 |
| `%v = tuple_get %t, <idx>` | 位置访问（`idx` 编译期常量） |
| `%p = struct_new %v0, %v1, ...` | 构造结构体（字段按声明顺序） |
| `%v = struct_get %p, <idx>` | 读字段 |
| `struct_set %p, <idx>, %v` | 写字段 |
| `%e = enum_make <vidx>, %v0, %v1, ...` | 构造枚举变体 |
| `%tag = enum_tag %e` | 取变体序号（`i32`） |
| `%v = enum_field %e, <idx>` | 取变体字段（`idx` 编译期常量） |

### 运行时支持

| 指令 | 说明 |
| --- | --- |
| `panic <msg_idx>` | 运行时 panic（越界、除零、缺键等） |
| `assert %cond` | 断言失败 panic |

整数常量的类型在类型检查阶段确定。当前指令表尚未单列 `u32` 常量和部分标量转换的指令。

## 生成约定

1. **常量池**　登记全局常量和字符串字面量，`const_str <idx>` 按下标引用字符串。指令表还列出了 `str_lit`，示例统一写作 `const_str`。
2. **栈槽**　函数入口统一分配局部绑定、迭代器索引和临时结果的槽位。初始化时才写入初值。
3. **名称**　`fresh_label()` 分配唯一的 `L_xxx` 标签，`fresh_temp()` 分配唯一的 `%tN` 临时值。
4. **内建函数**　在内建函数表中登记 `println`、`eprintln`、`__math_sqrt` 等。调用约定见[函数调用](lowering.md#函数调用)。
5. **模式匹配**　类型检查阶段验证穷尽性，IR 生成阶段按分支顺序生成测试和跳转。
