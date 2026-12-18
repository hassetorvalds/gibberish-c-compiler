#include "utils/diagnostic.hpp"
#include "lexer/lexer.hpp"

#include <nlohmann/json.hpp>

#include <fstream>
#include <iostream>
#include <string>

using nlohmann::json;

int main(int argc, char **argv)
{
  if (argc != 2)
    return 1;

  std::ifstream input(argv[1]);
  const auto cases = json::parse(input);
  if (!cases.is_array() || cases.empty())
    return 1;

  for (const auto &test : cases)
  {
    gibc::lexer::Lexer lexer(test.at("source").get<std::string>());
    json actual = json::array();
    try
    {
      while (true)
      {
        const auto token = lexer.nextToken();
        actual.push_back({std::string(gibc::lexer::tokenTypeName(token.type)), token.lexeme, token.range.begin.line,
                          token.range.begin.column});
        if (token.type == gibc::lexer::TokenType::END_OF_FILE)
        {
          const auto eof = lexer.nextToken();
          if (eof.type != token.type || !eof.lexeme.empty() || eof.range.begin.line != token.range.begin.line ||
              eof.range.begin.column != token.range.begin.column)
          {
            std::cerr << "Unstable EOF for " << test.at("source") << '\n';
            return 1;
          }
          break;
        }
      }
    }
    catch (const gibc::Diagnostic &error)
    {
      if (error.stage != gibc::Stage::Lexer || error.what()[0] == '\0')
      {
        std::cerr << "Invalid lexer diagnostic for " << test.at("source") << '\n';
        return 1;
      }
      actual = {{"offset", error.location.offset}, {"line", error.location.line}, {"column", error.location.column}};
    }

    if (actual != test.at("expected"))
    {
      std::cerr << "Source: " << test.at("source") << "\nExpected: " << test.at("expected") << "\nGot: " << actual
                << '\n';
      return 1;
    }
  }
}
