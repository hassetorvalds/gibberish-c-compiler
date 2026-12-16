#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace gibc
{
  enum class TokenType
  {
#define G_TOKEN(name, spelling) name,
#include "lexer/token.def"
#undef G_TOKEN
  };

  std::string_view tokenTypeName(TokenType type);
  std::optional<TokenType> fixedTokenType(std::string_view spelling);

  struct Token
  {
    TokenType type;
    std::string lexeme;
    std::size_t line;
    std::size_t column;
  };
}
