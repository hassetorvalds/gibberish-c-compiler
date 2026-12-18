#include "ir/generator.hpp"

// TODO 按静态类型选择 LLVM 指令，整数算术生成溢出检查，容器操作调用运行时。
// 比较产生 i1，逻辑与、或按需计算右侧；if 和 match 的正常分支通过结果槽汇合。
