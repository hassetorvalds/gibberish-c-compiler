#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace gibc
{
  struct DecodedChar
  {
    char32_t value;
    std::size_t width;
    const char *error = nullptr;
  };

  constexpr bool isUnicodeScalar(char32_t value)
  {
    return value <= 0x10FFFF && !(value >= 0xD800 && value <= 0xDFFF);
  }

  // 解码首个标量。width 是原文的字节数，失败时为 0。
  DecodedChar decodeUtf8(std::string_view text);
  void appendUtf8(std::string &text, char32_t value);
}
