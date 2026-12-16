#pragma once

namespace gibc::ast
{
  // TODO 定义带起始行列的 AST 节点。声明、变量引用和赋值目标需保留原名，
  // 并留出由语义阶段填写的符号编号。
  struct Expression;  // 字面量、路径、运算、调用、块、if 和 match 等
  struct Statement;   // 绑定、赋值、表达式语句、循环、跳转和返回
  struct Declaration; // let 或 var、绑定模式、可选类型标注和初始化表达式
  struct Block;       // 语句序列和可选的尾表达式
  struct Program;     // 按源码顺序排列的 struct、enum、impl 和 fn 顶层项
}
