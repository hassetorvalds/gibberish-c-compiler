#include "cursor.hpp"

#include "utils/diagnostic.hpp"
#include "utils/utf8.hpp"

#include <cassert>

namespace gibc::lexer
{
  std::size_t Cursor::utf8Width() const
  {
    if (static_cast<unsigned char>(peek()) < 0x80)
      return 1;
    const auto scalar = decodeUtf8(remaining());
    if (scalar.error)
      fail(scalar.error);
    return scalar.width;
  }

  void Cursor::advance()
  {
    if (atEnd())
      return;

    const char c = peek();
    location.offset += utf8Width();
    if (c == '\r' || c == '\n')
    {
      if (c != '\n' || location.offset < 2 || source[location.offset - 2] != '\r')
        ++location.line;
      location.column = 1;
    }
    else
    {
      ++location.column;
    }
  }

  void Cursor::advanceAscii(std::size_t count)
  {
    assert(count <= remaining().size());
    location.offset += count;
    location.column += count;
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
