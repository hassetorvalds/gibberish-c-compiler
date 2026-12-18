#pragma once

#include "utils/utf8.hpp"

#include <iosfwd>
#include <string_view>

namespace gibc
{
  // 输入从反斜杠开始，成功时 width 包含整个转义序列。
  DecodedChar decodeEscape(std::string_view text);

  enum class EscapeStyle
  {
    Lexeme,
    StringLiteral
  };

  void writeEscaped(std::ostream &out, std::string_view text, EscapeStyle style);
}
