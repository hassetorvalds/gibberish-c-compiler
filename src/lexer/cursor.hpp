#pragma once

#include "utils/source.hpp"

#include <cstddef>
#include <string_view>

namespace gibc::lexer
{
  // 借用 Lexer 的源码和位置。按字节前瞻，按 Unicode 标量前进。
  class Cursor
  {
  public:
    Cursor(std::string_view source, SourceLocation &position) : source(source), location(position)
    {
    }

    SourceLocation position() const
    {
      return location;
    }

    std::string_view remaining() const
    {
      return source.substr(location.offset);
    }

    bool atEnd() const
    {
      return location.offset == source.size();
    }

    char peek(std::size_t ahead = 0) const
    {
      return ahead < source.size() - location.offset ? source[location.offset + ahead] : '\0';
    }

    std::size_t utf8Width() const;
    void advance();
    // 仅用于已匹配的单行 ASCII 片段。
    void advanceAscii(std::size_t count);

    [[noreturn]] void fail(std::string_view message) const;
    [[noreturn]] static void fail(SourceLocation position, std::string_view message);

  private:
    std::string_view source;
    SourceLocation &location;
  };
}
