#include "lexer/token.hpp"

#include <array>
#include <iterator>
#include <unordered_map>

namespace gibc::lexer
{
  namespace
  {
    struct TokenInfo
    {
      TokenType type;
      std::string_view name;
      std::string_view spelling;
    };

    // 类型名取自枚举标识符，空字符串表示没有固定拼写。
#define TOKEN(type, spelling) {TokenType::type, #type, spelling}
    constexpr TokenInfo tokens[] = {
      TOKEN(END_OF_FILE, ""),
      TOKEN(IDENTIFIER, ""),
      TOKEN(INTEGER_LITERAL, ""),
      TOKEN(FLOAT_LITERAL, ""),
      TOKEN(CHAR_LITERAL, ""),
      TOKEN(STRING_LITERAL, ""),
      TOKEN(TUPLE_INDEX, ""),

      TOKEN(WILDCARD, "_"),
      TOKEN(TRUE_LITERAL, "true"),
      TOKEN(FALSE_LITERAL, "false"),

      TOKEN(KW_LET, "let"),
      TOKEN(KW_VAR, "var"),
      TOKEN(KW_CONST, "const"),
      TOKEN(KW_FN, "fn"),
      TOKEN(KW_STRUCT, "struct"),
      TOKEN(KW_ENUM, "enum"),
      TOKEN(KW_IMPL, "impl"),
      TOKEN(KW_IF, "if"),
      TOKEN(KW_ELIF, "elif"),
      TOKEN(KW_ELSE, "else"),
      TOKEN(KW_WHILE, "while"),
      TOKEN(KW_LOOP, "loop"),
      TOKEN(KW_FOR, "for"),
      TOKEN(KW_IN, "in"),
      TOKEN(KW_MATCH, "match"),
      TOKEN(KW_RETURN, "return"),
      TOKEN(KW_BREAK, "break"),
      TOKEN(KW_CONTINUE, "continue"),
      TOKEN(KW_SELF, "self"),
      TOKEN(KW_AS, "as"),

      TOKEN(TYPE_I32, "i32"),
      TOKEN(TYPE_U32, "u32"),
      TOKEN(TYPE_I64, "i64"),
      TOKEN(TYPE_F64, "f64"),
      TOKEN(TYPE_BOOL, "bool"),
      TOKEN(TYPE_CHAR, "char"),
      TOKEN(TYPE_STR, "str"),
      TOKEN(TYPE_LIST, "list"),
      TOKEN(TYPE_DICT, "dict"),

      TOKEN(PLUS, "+"),
      TOKEN(MINUS, "-"),
      TOKEN(STAR, "*"),
      TOKEN(SLASH, "/"),
      TOKEN(PERCENT, "%"),
      TOKEN(EQUAL_EQUAL, "=="),
      TOKEN(BANG_EQUAL, "!="),
      TOKEN(LESS, "<"),
      TOKEN(LESS_EQUAL, "<="),
      TOKEN(GREATER, ">"),
      TOKEN(GREATER_EQUAL, ">="),
      TOKEN(AND_AND, "&&"),
      TOKEN(OR_OR, "||"),
      TOKEN(BANG, "!"),
      TOKEN(ASSIGN, "="),
      TOKEN(PLUS_ASSIGN, "+="),
      TOKEN(MINUS_ASSIGN, "-="),
      TOKEN(STAR_ASSIGN, "*="),
      TOKEN(SLASH_ASSIGN, "/="),
      TOKEN(PERCENT_ASSIGN, "%="),
      TOKEN(COLON, ":"),
      TOKEN(ARROW, "->"),
      TOKEN(FAT_ARROW, "=>"),
      TOKEN(RANGE, ".."),
      TOKEN(RANGE_INCLUSIVE, "..="),

      TOKEN(LPAREN, "("),
      TOKEN(RPAREN, ")"),
      TOKEN(LBRACKET, "["),
      TOKEN(RBRACKET, "]"),
      TOKEN(LBRACE, "{"),
      TOKEN(RBRACE, "}"),
      TOKEN(COMMA, ","),
      TOKEN(SEMICOLON, ";"),
      TOKEN(DOT, "."),
      TOKEN(DOUBLE_COLON, "::"),
      TOKEN(PIPE, "|"),
    };
#undef TOKEN

    constexpr auto names = []
    {
      std::array<std::string_view, static_cast<std::size_t>(TokenType::COUNT)> result{};
      for (const auto &token : tokens)
        result[static_cast<std::size_t>(token.type)] = token.name;
      return result;
    }();

    constexpr bool validTokens()
    {
      if (std::size(tokens) != names.size())
        return false;
      for (auto name : names)
        if (name.empty())
          return false;
      for (std::size_t i = 0; i < std::size(tokens); ++i)
      {
        if (tokens[i].spelling.empty())
          continue;
        for (std::size_t j = 0; j < i; ++j)
          if (tokens[i].spelling == tokens[j].spelling)
            return false;
      }
      return true;
    }

    static_assert(validTokens(), "每种 Token 必须登记一次，固定拼写不能重复");
  }

  std::string_view tokenTypeName(TokenType type)
  {
    const auto index = static_cast<std::size_t>(type);
    return index < names.size() ? names[index] : "<invalid token>";
  }

  std::optional<TokenType> fixedTokenType(std::string_view spelling)
  {
    static const auto types = []
    {
      std::unordered_map<std::string_view, TokenType> result;
      for (const auto &token : tokens)
      {
        if (!token.spelling.empty())
          result.emplace(token.spelling, token.type);
      }
      return result;
    }();

    const auto it = types.find(spelling);
    if (it == types.end())
      return std::nullopt;
    return it->second;
  }
}
