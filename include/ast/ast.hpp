#pragma once

namespace gibc::ast
{
  // TODO 定义带起始行列的 AST 节点。声明、变量引用和赋值目标需保留原名，
  // 并留出由语义阶段填写的符号编号。
  struct Expression;  // 整数、变量、一元和二元运算
  struct Statement;   // 赋值、块、分支、循环、跳转和返回
  struct Declaration; // 单个 int 变量和可选的初始化表达式
  struct Block;       // 按源码顺序存放声明与语句
  struct Program;     // int main() 的函数体
}
