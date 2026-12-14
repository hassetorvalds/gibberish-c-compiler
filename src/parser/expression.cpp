#include "parser/parser.hpp"

// TODO 从 LogicalOr 逐层解析到 Primary。循环合并同级二元运算，
// 递归处理前缀一元运算和括号。赋值只在语句或 for 的指定位置出现。
