#include "semantic/analyzer.hpp"
#include "semantic/symbol_table.hpp"

// TODO 按源码顺序遍历块，在检查初始化式前登记声明，绑定读取和赋值目标。
// for 的作用域覆盖初始化、条件、更新和循环体。用循环深度检查 break 和 continue。
// 检查 main 函数体的最后一项是否为显式 return 语句。
