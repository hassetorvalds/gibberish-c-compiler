#include "lexer/lexer.hpp"

namespace gibc
{
  TokenType Lexer::scanSymbol()
  {
    // 最长的符号是 ..=。逐步缩短前缀，确保 >>= 拆成 > 和 >=。
    auto prefix = std::string_view(source).substr(cursor.offset, 3);
    while (!prefix.empty())
    {
      if (const auto type = fixedTokenType(prefix))
      {
        for (std::size_t i = 0; i < prefix.size(); ++i)
          advance();
        return *type;
      }
      prefix.remove_suffix(1);
    }

    if (peek() == '&')
      fail(cursor, "unsupported operator &");
    if (peek() == '\0')
      fail(cursor, "unexpected NUL character");
    fail(cursor, "illegal character '" + source.substr(cursor.offset, utf8Width()) + "'");
  }
}
