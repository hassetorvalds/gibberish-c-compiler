#include "parser/parser.hpp"

// TODO 按 Block、Declaration、Assignment 和 Statement 规则构造节点。
// 在块和 for 初始化中复用声明、赋值解析，由调用方消费分号。
// 递归解析嵌套语句，使 else 归属最近一个未配对的 if。
