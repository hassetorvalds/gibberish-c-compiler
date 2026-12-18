#include "utils/diagnostic.hpp"

namespace gibc
{
  Diagnostic::Diagnostic(Stage stage, SourceLocation location, std::string_view message)
    : std::runtime_error(std::string(message)), stage(stage), location(location)
  {
  }

  std::string formatDiagnostic(const Diagnostic &error, std::string_view path)
  {
    const auto *stage = error.stage == Stage::Lexer ? "Lexer" : "Parser";
    return std::string(path) + ": " + stage + " error: " + error.what() + " at " + std::to_string(error.location.line) +
           ":" + std::to_string(error.location.column);
  }
}
