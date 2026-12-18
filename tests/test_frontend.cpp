#include "utils/diagnostic.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
  using namespace gibc;
  using lexer::Lexer;
  using lexer::Token;
  using lexer::TokenType;

  void require(bool condition, const char *message)
  {
    if (!condition)
      throw std::logic_error(message);
  }

  void checkPosition(SourceLocation loc, std::size_t offset, std::size_t line, std::size_t column)
  {
    require(loc.offset == offset && loc.line == line && loc.column == column, "wrong source location");
  }

  void checkDiagnostic(const Diagnostic &error, Stage stage)
  {
    require(error.stage == stage, "wrong diagnostic stage");
    require(error.what()[0] != '\0', "missing diagnostic reason");
    const auto formatted = formatDiagnostic(error, "a.gib");
    require(formatted.find("a.gib") != std::string::npos, "missing diagnostic path");
    require(formatted.find(error.what()) != std::string::npos, "missing formatted reason");
  }

  void testLocations()
  {
    const auto tokens = Lexer(u8"\"中\r\n文\"\tx").tokenize();
    require(tokens.size() == 3, "missing token or EOF");
    checkPosition(tokens[0].range.begin, 0, 1, 1);
    checkPosition(tokens[0].range.end, 10, 2, 3);
    checkPosition(tokens[1].range.begin, 11, 2, 4);
    checkPosition(tokens[1].range.end, 12, 2, 5);
    checkPosition(tokens[2].range.begin, 12, 2, 5);
    checkPosition(tokens[2].range.end, 12, 2, 5);
  }

  void testParserDiagnostic()
  {
    try
    {
      parser::parse(Lexer("fn f() { let x = 1\n}").tokenize());
      require(false, "missing parser diagnostic");
    }
    catch (const Diagnostic &error)
    {
      checkDiagnostic(error, Stage::Parser);
      checkPosition(error.location, 19, 2, 1);
    }
  }

  void testEnd()
  {
    const auto tokens = Lexer("// comment\r\n").tokenize();
    require(parser::parse(tokens).items.empty(), "comment-only input");
    for (const std::vector<Token> &invalid :
         std::vector<std::vector<Token>>{{}, {Token{TokenType::Identifier, "x", {}}}, {tokens.back(), tokens.back()}})
    {
      try
      {
        parser::parse(invalid);
        require(false, "accepted malformed token sequence");
      }
      catch (const std::invalid_argument &)
      {
      }
    }
  }

  void testDiagnostic()
  {
    try
    {
      Lexer(u8"// 中\n @").tokenize();
      require(false, "missing lexer diagnostic");
    }
    catch (const Diagnostic &error)
    {
      checkDiagnostic(error, Stage::Lexer);
      checkPosition(error.location, 8, 2, 2);
    }
  }
}

int main()
{
  try
  {
    testLocations();
    testParserDiagnostic();
    testEnd();
    testDiagnostic();
  }
  catch (const std::exception &error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
