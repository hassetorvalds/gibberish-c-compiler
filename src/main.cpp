#include "common/diagnostic.hpp"
#include "lexer/lexer.hpp"

#include <CLI11.hpp>

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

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

  void printTokens(std::ostream &out, const std::vector<gibc::Token> &tokens)
  {
    std::size_t maxLine = 0;
    std::size_t maxColumn = 0;
    std::size_t maxTypeLength = 4;
    for (const auto &token : tokens)
    {
      if (token.type == gibc::TokenType::END_OF_FILE)
        break;
      maxLine = token.range.begin.line;
      maxColumn = std::max(maxColumn, token.range.begin.column);
      maxTypeLength = std::max(maxTypeLength, gibc::tokenTypeName(token.type).size());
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

    printColumns("Line", "Col", "Type");
    out << "Lexeme\n";
    printColumns(std::string(lineWidth, '-'), std::string(colWidth, '-'), std::string(typeWidth, '-'));
    out << "------\n";
    for (const auto &token : tokens)
    {
      if (token.type == gibc::TokenType::END_OF_FILE)
        break;
      printColumns(token.range.begin.line, token.range.begin.column, gibc::tokenTypeName(token.type));
      printLexeme(out, token.lexeme);
      out << '\n';
    }
  }
}

int main(int argc, char **argv)
{
  CLI::App app{"GibCC - Compiler for the Gibberish language"};
  std::string path;
  app.add_option("source", path, "Gibberish source file (.gib)")->required()->check(CLI::ExistingFile);
  app.add_flag("--tokens", "Print a token table with source positions (default)");
  CLI11_PARSE(app, argc, argv);

  std::ifstream input(path, std::ios::binary);
  if (!input)
  {
    std::cerr << path << ": cannot open source file\n";
    return 1;
  }

  try
  {
    gibc::Lexer lexer(std::string{std::istreambuf_iterator<char>(input), {}});
    printTokens(std::cout, lexer.tokenize());
  }
  catch (const std::ios_base::failure &error)
  {
    std::cerr << path << ": cannot read source file: " << error.what() << '\n';
    return 1;
  }
  catch (const gibc::Diagnostic &error)
  {
    std::cerr << error.format(path) << '\n';
    return 1;
  }
}
