#include "lexer/cursor.hpp"

#include "utils/diagnostic.hpp"
#include "utils/utf8.hpp"

#include <utility>

namespace gibc::lexer
{
  Cursor::Cursor(std::string text) : source(std::move(text))
  {
  }

  std::string_view Cursor::remaining() const
  {
    return std::string_view(source).substr(location.offset);
  }

  std::string_view Cursor::since(SourceLocation start) const
  {
    return std::string_view(source).substr(start.offset, location.offset - start.offset);
  }

  std::string_view Cursor::current() const
  {
    if (atEnd())
      return {};
    const auto text = remaining();
    const auto scalar = decodeUtf8(text);
    if (scalar.error)
      fail(scalar.error);
    return text.substr(0, scalar.width);
  }

  void Cursor::advance(std::size_t count)
  {
    for (std::size_t i = 0; i < count && !atEnd(); ++i)
    {
      const char c = peek();
      location.offset += static_cast<unsigned char>(c) < 0x80 ? 1 : current().size();
      if (c == '\r' || c == '\n')
      {
        // CRLF 占两个标量，只在 CR 处换行。
        if (c != '\n' || location.offset < 2 || source[location.offset - 2] != '\r')
          ++location.line;
        location.column = 1;
      }
      else
      {
        ++location.column;
      }
    }
  }

  void Cursor::fail(std::string_view message) const
  {
    fail(location, message);
  }

  void Cursor::fail(SourceLocation position, std::string_view message)
  {
    throw Diagnostic(Stage::Lexer, position, message);
  }
}
