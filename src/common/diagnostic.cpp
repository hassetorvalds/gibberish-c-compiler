#include "common/diagnostic.hpp"

namespace gibc
{
  namespace
  {
    const char *stageName(Stage stage)
    {
      switch (stage)
      {
      case Stage::Lexer:
        return "Lexer";
      case Stage::Parser:
        return "Parser";
      case Stage::Semantic:
        return "Semantic";
      case Stage::IR:
        return "IR";
      }
      return "Compiler";
    }
  }

  Diagnostic::Diagnostic(Stage stage, SourceLocation location, std::string_view message)
    : std::runtime_error(std::string(message) + " at " + std::to_string(location.line) + ":" +
                         std::to_string(location.column)),
      stage(stage), location(location)
  {
  }

  std::string Diagnostic::format(std::string_view path) const
  {
    return std::string(path) + ": " + stageName(stage) + " error: " + what();
  }
}
