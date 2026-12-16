#include "semantic/analyzer.hpp"
#include "semantic/symbol_table.hpp"

// TODO 检查名称绑定、类型和可变性。拒绝 let、var 和 for-in 中可能匹配失败的模式。
// 检查 break 和 continue 所属的循环，以及显式返回值和函数体尾表达式的类型。
// Gibberish 的入口函数 main 无参数，返回 ()。
