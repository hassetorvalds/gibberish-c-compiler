#include "lexer/token.hpp"

#include <iterator>
#include <unordered_map>

namespace gibc
{
  namespace
  {
    struct TokenInfo
    {
      std::string_view name;
      std::string_view spelling;
    };

    constexpr TokenInfo tokens[] = {
#define G_TOKEN(name, spelling) {#name, spelling},
#include "lexer/token.def"
#undef G_TOKEN
    };
  }

  std::string_view tokenTypeName(TokenType type)
  {
    const auto index = static_cast<std::size_t>(type);
    return index < std::size(tokens) ? tokens[index].name : "<invalid token>";
  }

  std::optional<TokenType> fixedTokenType(std::string_view spelling)
  {
    static const auto types = []
    {
      std::unordered_map<std::string_view, TokenType> result;
      for (std::size_t i = 0; i < std::size(tokens); ++i)
      {
        if (!tokens[i].spelling.empty())
          result.emplace(tokens[i].spelling, static_cast<TokenType>(i));
      }
      return result;
    }();

    const auto it = types.find(spelling);
    if (it == types.end())
      return std::nullopt;
    return it->second;
  }
}
