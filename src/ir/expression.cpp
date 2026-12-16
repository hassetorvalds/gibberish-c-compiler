#include "ir/generator.hpp"

// TODO 分别处理求值和条件跳转。算术运算产生临时值，逻辑与、或按需计算右侧。
// 比较和逻辑运算产生 bool 值。if 和 match 的正常分支通过结果槽汇合。
