#pragma once

#include "ir/ir.hpp"

#include <iosfwd>

namespace gibc::ir
{
  // 预留给 --ir，按指令顺序输出三地址码。
  void print(const Program &program, std::ostream &out);
}
