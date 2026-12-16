#pragma once

#include "common/source.hpp"

#include <stdexcept>
#include <string>
#include <string_view>

namespace gibc
{
  enum class Stage
  {
    Lexer,
    Parser,
    Semantic,
    IR
  };

  // 各阶段只报告位置和原因。驱动程序负责补充文件名并决定如何输出。
  class Diagnostic : public std::runtime_error
  {
  public:
    Diagnostic(Stage stage, SourceLocation location, std::string_view message);
    std::string format(std::string_view path) const;

    const Stage stage;
    const SourceLocation location;
  };
}
