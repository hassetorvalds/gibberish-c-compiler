#include "utils/utf8.hpp"

#include <stdexcept>

namespace gibc
{
  DecodedChar decodeUtf8(std::string_view text)
  {
    constexpr DecodedChar invalid{0, 0, "invalid UTF-8"};
    if (text.empty())
      return invalid;
    const auto first = static_cast<unsigned char>(text.front());
    if (first < 0x80)
      return {first, 1};
    if (first < 0xC2 || first > 0xF4)
      return invalid;

    const std::size_t width = first < 0xE0 ? 2 : first < 0xF0 ? 3 : 4;
    if (text.size() < width)
      return invalid;
    char32_t value = first & (0x7F >> width);
    for (std::size_t i = 1; i < width; ++i)
    {
      const auto byte = static_cast<unsigned char>(text[i]);
      if ((byte & 0xC0) != 0x80)
        return invalid;
      value = (value << 6) | (byte & 0x3F);
    }
    if ((width == 3 && value < 0x800) || (width == 4 && value < 0x10000) || !isUnicodeScalar(value))
      return invalid;
    return {value, width};
  }

  void appendUtf8(std::string &text, char32_t value)
  {
    if (value < 0x80)
    {
      text += static_cast<char>(value);
      return;
    }
    if (!isUnicodeScalar(value))
      throw std::invalid_argument("invalid Unicode scalar");
    const int width = value < 0x800 ? 2 : value < 0x10000 ? 3 : 4;
    const int prefix = width == 2 ? 0xC0 : width == 3 ? 0xE0 : 0xF0;
    text += static_cast<char>(prefix | (value >> (6 * (width - 1))));
    for (int i = width - 2; i >= 0; --i)
      text += static_cast<char>(0x80 | ((value >> (6 * i)) & 0x3F));
  }
}
