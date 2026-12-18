#include "lexer/printer.hpp"

#include "utils/escape.hpp"

#include <algorithm>
#include <iomanip>
#include <ostream>
#include <string>

namespace gibc::lexer
{
  void print(const std::vector<Token> &tokens, std::ostream &out)
  {
    std::size_t maxLine = 0;
    std::size_t maxColumn = 0;
    std::size_t maxTypeLength = 4;
    for (const auto &token : tokens)
    {
      if (token.type == TokenType::END_OF_FILE)
        break;
      maxLine = token.range.begin.line;
      maxColumn = std::max(maxColumn, token.range.begin.column);
      maxTypeLength = std::max(maxTypeLength, tokenTypeName(token.type).size());
    }
    if (maxLine == 0)
      return;

    const int lineWidth = std::max(4, static_cast<int>(std::to_string(maxLine).size()));
    const int colWidth = std::max(3, static_cast<int>(std::to_string(maxColumn).size()));
    const int typeWidth = static_cast<int>(maxTypeLength);
    auto printColumns = [&](auto line, auto column, std::string_view type)
    {
      out << std::right << std::setw(lineWidth) << line << "  " << std::setw(colWidth) << column << "  " << std::left
          << std::setw(typeWidth) << type << "  ";
    };

    const auto flags = out.flags();
    printColumns("Line", "Col", "Type");
    out << "Lexeme\n";
    printColumns(std::string(lineWidth, '-'), std::string(colWidth, '-'), std::string(typeWidth, '-'));
    out << "------\n";
    for (const auto &token : tokens)
    {
      if (token.type == TokenType::END_OF_FILE)
        break;
      printColumns(token.range.begin.line, token.range.begin.column, tokenTypeName(token.type));
      writeEscaped(out, token.lexeme, EscapeStyle::Lexeme);
      out << '\n';
    }
    out.flags(flags);
  }
}
