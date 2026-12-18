#include "lexer/token.hpp"

#include <iterator>
#include <unordered_map>

namespace gibc::lexer
{
  namespace
  {
    struct TokenInfo
    {
      std::string_view name;
      std::string_view spelling;
    };

    // 与 TokenType 的枚举顺序一致，空字符串表示没有固定拼写。
    constexpr TokenInfo tokens[] = {
      {"END_OF_FILE", ""},
      {"IDENTIFIER", ""},
      {"INTEGER_LITERAL", ""},
      {"FLOAT_LITERAL", ""},
      {"CHAR_LITERAL", ""},
      {"STRING_LITERAL", ""},
      {"TUPLE_INDEX", ""},

      {"WILDCARD", "_"},
      {"TRUE_LITERAL", "true"},
      {"FALSE_LITERAL", "false"},

      {"KW_LET", "let"},
      {"KW_VAR", "var"},
      {"KW_CONST", "const"},
      {"KW_FN", "fn"},
      {"KW_STRUCT", "struct"},
      {"KW_ENUM", "enum"},
      {"KW_IMPL", "impl"},
      {"KW_IF", "if"},
      {"KW_ELIF", "elif"},
      {"KW_ELSE", "else"},
      {"KW_WHILE", "while"},
      {"KW_LOOP", "loop"},
      {"KW_FOR", "for"},
      {"KW_IN", "in"},
      {"KW_MATCH", "match"},
      {"KW_RETURN", "return"},
      {"KW_BREAK", "break"},
      {"KW_CONTINUE", "continue"},
      {"KW_SELF", "self"},
      {"KW_AS", "as"},

      {"TYPE_I32", "i32"},
      {"TYPE_U32", "u32"},
      {"TYPE_I64", "i64"},
      {"TYPE_F64", "f64"},
      {"TYPE_BOOL", "bool"},
      {"TYPE_CHAR", "char"},
      {"TYPE_STR", "str"},
      {"TYPE_LIST", "list"},
      {"TYPE_DICT", "dict"},

      {"PLUS", "+"},
      {"MINUS", "-"},
      {"STAR", "*"},
      {"SLASH", "/"},
      {"PERCENT", "%"},
      {"EQUAL_EQUAL", "=="},
      {"BANG_EQUAL", "!="},
      {"LESS", "<"},
      {"LESS_EQUAL", "<="},
      {"GREATER", ">"},
      {"GREATER_EQUAL", ">="},
      {"AND_AND", "&&"},
      {"OR_OR", "||"},
      {"BANG", "!"},
      {"ASSIGN", "="},
      {"PLUS_ASSIGN", "+="},
      {"MINUS_ASSIGN", "-="},
      {"STAR_ASSIGN", "*="},
      {"SLASH_ASSIGN", "/="},
      {"PERCENT_ASSIGN", "%="},
      {"COLON", ":"},
      {"ARROW", "->"},
      {"FAT_ARROW", "=>"},
      {"RANGE", ".."},
      {"RANGE_INCLUSIVE", "..="},

      {"LPAREN", "("},
      {"RPAREN", ")"},
      {"LBRACKET", "["},
      {"RBRACKET", "]"},
      {"LBRACE", "{"},
      {"RBRACE", "}"},
      {"COMMA", ","},
      {"SEMICOLON", ";"},
      {"DOT", "."},
      {"DOUBLE_COLON", "::"},
      {"PIPE", "|"},
    };

    static_assert(std::size(tokens) == static_cast<std::size_t>(TokenType::PIPE) + 1);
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
