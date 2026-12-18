#pragma once

#include "utils/source.hpp"

#include <stdexcept>
#include <string>
#include <string_view>

namespace gibc
{
  enum class Stage
  {
    Lexer,
    Parser,
    Semantic
  };

  class Diagnostic : public std::runtime_error
  {
  public:
    Diagnostic(Stage stage, SourceLocation location, std::string_view message);

    const Stage stage;
    const SourceLocation location;
  };

  std::string formatDiagnostic(const Diagnostic &error, std::string_view path);
}
