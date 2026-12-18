#include "utils/escape.hpp"

#include <charconv>
#include <cstdint>
#include <ostream>
#include <utility>

namespace gibc
{
  namespace
  {
    constexpr std::pair<char, unsigned char> controls[] = {{'n', '\n'}, {'r', '\r'}, {'t', '\t'}, {'0', '\0'}};

    void writeControl(std::ostream &out, unsigned char byte, EscapeStyle style)
    {
      if (style == EscapeStyle::Lexeme)
      {
        for (auto [code, value] : controls)
        {
          if (byte == value)
          {
            out << '\\' << code;
            return;
          }
        }
      }
      constexpr char hex[] = "0123456789ABCDEF";
      out << "\\x" << hex[byte >> 4] << hex[byte & 15];
    }
  }

  DecodedChar decodeEscape(std::string_view text)
  {
    if (text.size() < 2 || text.front() != '\\')
      return {0, 0, "incomplete escape"};
    const char code = text[1];
    if (code == '\\' || code == '\'' || code == '"')
      return {static_cast<char32_t>(code), 2};
    for (auto [key, value] : controls)
    {
      if (code == key)
        return {value, 2};
    }
    if (code != 'u')
      return {0, 0, "unknown escape"};

    constexpr DecodedChar invalid{0, 0, "invalid Unicode escape"};
    constexpr DecodedChar invalidScalar{0, 0, "invalid Unicode scalar"};
    if (text.size() < 3 || text[2] != '{')
      return invalid;
    const auto end = text.data() + text.size();
    std::uint32_t value = 0;
    const auto [ptr, ec] = std::from_chars(text.data() + 3, end, value, 16);
    if (ec == std::errc::result_out_of_range || value > 0x10FFFF)
      return invalidScalar;
    if (ec != std::errc{} || ptr == end || *ptr != '}')
      return invalid;
    if (!isUnicodeScalar(value))
      return invalidScalar;
    return {value, static_cast<std::size_t>(ptr - text.data()) + 1};
  }

  void writeEscaped(std::ostream &out, std::string_view text, EscapeStyle style)
  {
    for (unsigned char c : text)
    {
      if (c < 0x20 || c == 0x7F)
        writeControl(out, c, style);
      else if (style == EscapeStyle::StringLiteral && (c == '"' || c == '\\'))
        out << '\\' << c;
      else
        out << c;
    }
  }
}
