#include "parser_impl.hpp"

#include "utils/escape.hpp"
#include "utils/utf8.hpp"

#include <algorithm>
#include <charconv>
#include <string_view>

namespace gibc::parser
{
  using namespace ast;

  std::size_t Parser::tupleIndex()
  {
    const auto &token = expect(T::TUPLE_INDEX);
    std::size_t value = 0;
    const auto &text = token.lexeme;
    if (std::from_chars(text.data(), text.data() + text.size(), value).ec != std::errc{})
      fail(token.range.begin, "tuple index out of range");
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
        fail(token.range.begin, "floating-point literal out of range");
      return std::make_unique<FloatLiteral>(value, token.range);
    }
    const bool hex = text.compare(0, 2, "0x") == 0;
    std::uint64_t value = 0;
    if (std::from_chars(text.data() + (hex ? 2 : 0), end, value, hex ? 16 : 10).ec != std::errc{})
      fail(token.range.begin, "integer literal out of range");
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
    {
      const auto scalar = !text.empty() && text.front() == '\\' ? decodeEscape(text) : decodeUtf8(text);
      if (scalar.error)
        fail(token.range.begin, scalar.error);
      return std::make_unique<CharLiteral>(scalar.value, token.range);
    }

    std::string value;
    value.reserve(text.size());
    while (!text.empty())
    {
      const auto escape = text.find('\\');
      value.append(text.substr(0, escape));
      if (escape == std::string_view::npos)
        break;
      const auto scalar = decodeEscape(text.substr(escape));
      if (scalar.error)
        fail(token.range.begin, scalar.error);
      appendUtf8(value, scalar.value);
      text.remove_prefix(escape + scalar.width);
    }
    return std::make_unique<StringLiteral>(std::move(value), token.range);
  }
}
