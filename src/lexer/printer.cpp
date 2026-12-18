#include "lexer/printer.hpp"

#include <algorithm>
#include <iomanip>
#include <ostream>
#include <string>
#include <string_view>

namespace
{
  // 控制字符只在显示时转义，保留源码中的引号、反斜杠和 UTF-8 文本。
  void printLexeme(std::ostream &out, std::string_view lexeme)
  {
    constexpr char hex[] = "0123456789ABCDEF";
    for (char c : lexeme)
    {
      const auto byte = static_cast<unsigned char>(c);
      switch (c)
      {
      case '\n':
        out << "\\n";
        break;
      case '\r':
        out << "\\r";
        break;
      case '\t':
        out << "\\t";
        break;
      case '\0':
        out << "\\0";
        break;
      default:
        if (byte < 0x20 || byte == 0x7F)
          out << "\\x" << hex[byte >> 4] << hex[byte & 0xF];
        else
          out.put(c);
      }
    }
  }
}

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
      printLexeme(out, token.lexeme);
      out << '\n';
    }
    out.flags(flags);
  }
}
