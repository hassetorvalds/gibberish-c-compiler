#pragma once

#include <cstddef>

namespace gibc
{
  struct SourceLocation
  {
    std::size_t offset = 0; // UTF-8 字节偏移
    std::size_t line = 1;
    std::size_t column = 1; // 按 Unicode 标量计数
  };

  // 左闭右开 [begin, end)，EOF 的起止位置相同。
  struct SourceRange
  {
    SourceLocation begin;
    SourceLocation end;
  };
}
