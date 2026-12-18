#pragma once

#include "utils/source.hpp"

#include <cstddef>
#include <string>
#include <string_view>

namespace gibc::lexer
{
  // 按字节前瞻，按 Unicode 标量前进。源码切片的有效期跟随游标。
  class Cursor
  {
  public:
    explicit Cursor(std::string text);

    bool atEnd() const
    {
      return location.offset >= source.size();
    }

    char peek(std::size_t ahead = 0) const
    {
      if (atEnd() || ahead >= source.size() - location.offset)
        return '\0';
      return source[location.offset + ahead];
    }

    SourceLocation position() const
    {
      return location;
    }

    std::string_view remaining() const;
    std::string_view since(SourceLocation start) const;
    std::string_view current() const;

    void advance(std::size_t count = 1);

    [[noreturn]] void fail(std::string_view message) const;
    [[noreturn]] static void fail(SourceLocation position, std::string_view message);

  private:
    std::string source;
    SourceLocation location;
  };
}
