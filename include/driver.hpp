#pragma once

#include <iosfwd>
#include <string>

namespace gibc::driver
{
  enum class Output
  {
    Tokens,
    Ast,
    Check,
    Ir
  };

  struct Options
  {
    std::string sourcePath;
    Output output = Output::Tokens;
  };

  // 读取源码并执行所需编译阶段，成功返回 0，失败时向 errors 写入诊断并返回 1。
  int run(const Options &options, std::ostream &out, std::ostream &errors);
}
