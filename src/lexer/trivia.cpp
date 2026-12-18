#include "lexer/lexer.hpp"

namespace gibc::lexer
{
  void Lexer::skipTrivia()
  {
    while (!atEnd())
    {
      const char c = peek();
      if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
      {
        advance();
        continue;
      }

      if (c != '/' || peek(1) != '/')
        return;

      while (!atEnd() && peek() != '\r' && peek() != '\n')
        advance();
    }
  }
}
