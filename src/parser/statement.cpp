#include "parser/parser.hpp"

// TODO 按 Block 规则区分语句和尾表达式。let、var 和 for-in 复用模式解析。
// 解析 SimpleStmt 时先读取表达式，再根据赋值运算符或分号区分赋值和表达式语句。
