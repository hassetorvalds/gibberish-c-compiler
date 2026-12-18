#include "utils/diagnostic.hpp"
#include "lexer/lexer.hpp"
#include "parser/token_stream.hpp"

#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace
{
  using namespace gibc;
  using lexer::Lexer;
  using lexer::Token;
  using lexer::TokenType;
  using parser::TokenStream;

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

  void testStream()
  {
    const auto tokens = Lexer("let x = 1\n}").tokenize();
    TokenStream stream(tokens);
    require(stream.peek(1).lexeme == "x", "lookahead");
    require(!stream.match(TokenType::KW_VAR) && stream.check(TokenType::KW_LET), "failed match moved cursor");
    require(stream.match(TokenType::KW_LET), "match let");
    require(stream.expect(TokenType::IDENTIFIER).lexeme == "x", "expect identifier");
    require(stream.advance().type == TokenType::ASSIGN, "advance");
    stream.expect(TokenType::INTEGER_LITERAL);
    try
    {
      stream.expect(TokenType::SEMICOLON);
      require(false, "missing parser diagnostic");
    }
    catch (const Diagnostic &error)
    {
      checkDiagnostic(error, Stage::Parser);
      checkPosition(error.location, 10, 2, 1);
    }
    require(stream.peek(std::numeric_limits<std::size_t>::max()).type == TokenType::END_OF_FILE, "large lookahead");
    stream.expect(TokenType::RBRACE);
    require(stream.atEnd() && &stream.advance() == &tokens.back() && stream.atEnd(), "unstable EOF");
  }

  void testTypeClose()
  {
    const auto tokens = Lexer(">= >= >").tokenize();
    TokenStream stream(tokens);
    stream.expectTypeClose();
    checkPosition(stream.previousEnd(), 1, 1, 2);
    require(stream.peek(1).type == TokenType::GREATER_EQUAL, "lost lookahead after split");
    const auto &first = stream.expect(TokenType::ASSIGN);
    stream.expectTypeClose();
    checkPosition(stream.expect(TokenType::ASSIGN).range.begin, 4, 1, 5);
    checkPosition(first.range.begin, 1, 1, 2);
    checkPosition(first.range.end, 2, 1, 3);
    stream.expectTypeClose();
    require(stream.atEnd() && tokens[0].type == TokenType::GREATER_EQUAL, "type close changed original tokens");
  }

  void testEnd()
  {
    const auto tokens = Lexer("// comment\r\n").tokenize();
    TokenStream stream(tokens);
    require(tokens.size() == 1 && stream.atEnd(), "comment-only input");
    checkPosition(stream.peek().range.begin, 12, 2, 1);
    for (const std::vector<Token> &invalid :
         std::vector<std::vector<Token>>{{}, {Token{TokenType::IDENTIFIER, "x", {}}}, {tokens.back(), tokens.back()}})
    {
      try
      {
        TokenStream bad(invalid);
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
    testStream();
    testTypeClose();
    testEnd();
    testDiagnostic();
  }
  catch (const std::exception &error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
