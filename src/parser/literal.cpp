#include "parser_impl.hpp"

#include "common/diagnostic.hpp"

#include <algorithm>
#include <charconv>
#include <string_view>

namespace gibc::parser
{
  using namespace ast;

  namespace
  {
    // 词法器已验证 UTF-8、转义和字符长度。这里将原文还原成标量值。
    char32_t readScalar(std::string_view &text)
    {
      const auto first = static_cast<unsigned char>(text.front());
      text.remove_prefix(1);
      if (first == '\\')
      {
        const char code = text.front();
        text.remove_prefix(1);
        switch (code)
        {
        case 'n':
          return '\n';
        case 'r':
          return '\r';
        case 't':
          return '\t';
        case '0':
          return '\0';
        case 'u':
        {
          const auto close = text.find('}');
          std::uint32_t value = 0;
          std::from_chars(text.data() + 1, text.data() + close, value, 16);
          text.remove_prefix(close + 1);
          return value;
        }
        default:
          return code;
        }
      }
      if (first < 0x80)
        return first;
      const int width = first < 0xE0 ? 2 : first < 0xF0 ? 3 : 4;
      char32_t value = first & (0x7F >> width);
      for (int i = 1; i < width; ++i)
      {
        value = (value << 6) | (text.front() & 0x3F);
        text.remove_prefix(1);
      }
      return value;
    }

    void appendScalar(std::string &text, char32_t value)
    {
      if (value < 0x80)
      {
        text += static_cast<char>(value);
        return;
      }
      const int width = value < 0x800 ? 2 : value < 0x10000 ? 3 : 4;
      const int prefix = width == 2 ? 0xC0 : width == 3 ? 0xE0 : 0xF0;
      text += static_cast<char>(prefix | (value >> (6 * (width - 1))));
      for (int i = width - 2; i >= 0; --i)
        text += static_cast<char>(0x80 | ((value >> (6 * i)) & 0x3F));
    }
  }

  std::size_t Parser::tupleIndex()
  {
    const auto &token = expect(T::TUPLE_INDEX);
    std::size_t value = 0;
    const auto &text = token.lexeme;
    if (std::from_chars(text.data(), text.data() + text.size(), value).ec != std::errc{})
      throw Diagnostic(Stage::Parser, token.range.begin, "tuple index out of range");
    return value;
  }

  std::unique_ptr<NumericLiteral> Parser::number()
  {
    if (!check(T::INTEGER_LITERAL) && !check(T::FLOAT_LITERAL))
      expected("numeric literal");
    const auto &token = advance();
    auto text = token.lexeme;
    text.erase(std::remove(text.begin(), text.end(), '_'), text.end());
    const auto end = text.data() + text.size();
    if (token.type == T::FLOAT_LITERAL)
    {
      double value = 0;
      if (std::from_chars(text.data(), end, value).ec != std::errc{})
        throw Diagnostic(Stage::Parser, token.range.begin, "floating-point literal out of range");
      return std::make_unique<FloatLiteral>(value, token.range);
    }
    const bool hex = text.compare(0, 2, "0x") == 0;
    std::uint64_t value = 0;
    if (std::from_chars(text.data() + (hex ? 2 : 0), end, value, hex ? 16 : 10).ec != std::errc{})
      throw Diagnostic(Stage::Parser, token.range.begin, "integer literal out of range");
    return std::make_unique<IntegerLiteral>(value, token.range);
  }

  std::unique_ptr<Literal> Parser::literal()
  {
    if (check(T::INTEGER_LITERAL) || check(T::FLOAT_LITERAL))
      return number();
    if (check(T::TRUE_LITERAL) || check(T::FALSE_LITERAL))
    {
      const auto &token = advance();
      return std::make_unique<BoolLiteral>(token.type == T::TRUE_LITERAL, token.range);
    }
    if (!check(T::CHAR_LITERAL) && !check(T::STRING_LITERAL))
      return nullptr;

    const auto &token = advance();
    auto text = std::string_view(token.lexeme).substr(1, token.lexeme.size() - 2);
    if (token.type == T::CHAR_LITERAL)
      return std::make_unique<CharLiteral>(readScalar(text), token.range);

    std::string value;
    value.reserve(text.size());
    while (!text.empty())
    {
      const auto escape = text.find('\\');
      value.append(text.substr(0, escape));
      if (escape == std::string_view::npos)
        break;
      text.remove_prefix(escape);
      appendScalar(value, readScalar(text));
    }
    return std::make_unique<StringLiteral>(std::move(value), token.range);
  }
}
