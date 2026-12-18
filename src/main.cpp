#include "ast/printer.hpp"
#include "utils/diagnostic.hpp"
#include "lexer/lexer.hpp"
#include "lexer/printer.hpp"
#include "parser/parser.hpp"

#include <CLI11.hpp>

#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

int main(int argc, char **argv)
{
  CLI::App app{"GibCC - Compiler for the Gibberish language"};
  std::string path;
  app.add_option("source", path, "Gibberish source file (.gib)")->required()->check(CLI::ExistingFile);
  bool printAst = false;
  auto *tokensFlag = app.add_flag("--tokens", "Print a token table with source positions (default)");
  app.add_flag("--ast", printAst, "Print the abstract syntax tree")->excludes(tokensFlag);
  CLI11_PARSE(app, argc, argv);

  std::ifstream input(path, std::ios::binary);
  if (!input)
  {
    std::cerr << path << ": cannot open source file\n";
    return 1;
  }

  try
  {
    gibc::lexer::Lexer lexer(std::string{std::istreambuf_iterator<char>(input), {}});
    const auto tokens = lexer.tokenize();
    if (printAst)
      gibc::ast::print(gibc::parser::parse(tokens), std::cout);
    else
      gibc::lexer::print(tokens, std::cout);
  }
  catch (const std::ios_base::failure &error)
  {
    std::cerr << path << ": cannot read source file: " << error.what() << '\n';
    return 1;
  }
  catch (const gibc::Diagnostic &error)
  {
    std::cerr << gibc::formatDiagnostic(error, path) << '\n';
    return 1;
  }
}
