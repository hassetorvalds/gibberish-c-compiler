#include "lexer/lexer.hpp"

#include <CLI11.hpp>

#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>

int main(int argc, char **argv)
{
  CLI::App app{"GibCC - Compiler for the Gibberish language"};
  std::string path;
  app.add_option("source", path, "Gibberish source file (.gib)")->required()->check(CLI::ExistingFile);
  app.add_flag("--tokens", "Print tokens with line and column numbers (default)");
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
    std::ostringstream output;
    while (true)
    {
      const auto token = lexer.nextToken();
      if (token.type == gibc::TokenType::END_OF_FILE)
        break;

      output << "Token: " << token.lexeme << ", Type: " << gibc::tokenTypeName(token.type) << ", Line: " << token.line
             << ", Column: " << token.column << '\n';
    }
    std::cout << output.str();
  }
  catch (const std::ios_base::failure &error)
  {
    std::cerr << path << ": cannot read source file: " << error.what() << '\n';
    return 1;
  }
  catch (const std::runtime_error &error)
  {
    std::cerr << path << ": Lexer error: " << error.what() << '\n';
    return 1;
  }
}
