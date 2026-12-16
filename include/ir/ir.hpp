#pragma once

namespace gibc::ir
{
  // TODO 定义四元式和有序指令序列，保留结构化操作数供打印和测试使用。
  enum class Opcode;
  struct Operand; // 整数、绑定后的变量、临时变量或标签
  struct Quad;    // (op, arg1, arg2, result)
  struct Program;
}
