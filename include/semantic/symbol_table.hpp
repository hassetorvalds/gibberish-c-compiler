#pragma once

namespace gibc::semantic
{
  // TODO 为每个声明保存原名、唯一编号与声明位置。
  // SymbolTable 维护作用域栈，提供入栈、出栈、当前层声明和逐层查找。
  struct Symbol;
  class SymbolTable;
}
