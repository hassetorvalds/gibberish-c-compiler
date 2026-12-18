#include "utils/diagnostic.hpp"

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
      }
      return "Unknown";
    }
  }

  Diagnostic::Diagnostic(Stage stage, SourceLocation location, std::string_view message)
    : std::runtime_error(std::string(message)), stage(stage), location(location)
  {
  }

  std::string formatDiagnostic(const Diagnostic &error, std::string_view path)
  {
    const auto *stage = stageName(error.stage);
    return std::string(path) + ": " + stage + " error: " + error.what() + " at " + std::to_string(error.location.line) +
           ":" + std::to_string(error.location.column);
  }
}
