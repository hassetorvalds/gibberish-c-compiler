#include "lexer/token.hpp"

#include <array>
#include <iterator>
#include <unordered_map>

namespace gibc::lexer
{
  namespace
  {
    using T = TokenType;

    struct TokenInfo
    {
      TokenType type;
      std::string_view name;
      std::string_view spelling = {};
    };

    constexpr TokenInfo tokens[] = {
      {T::EndOfFile, "END_OF_FILE"},
      {T::Identifier, "IDENTIFIER"},
      {T::IntegerLiteral, "INTEGER_LITERAL"},
      {T::FloatLiteral, "FLOAT_LITERAL"},
      {T::CharLiteral, "CHAR_LITERAL"},
      {T::StringLiteral, "STRING_LITERAL"},
      {T::TupleIndex, "TUPLE_INDEX"},

      {T::Wildcard, "WILDCARD", "_"},
      {T::TrueLiteral, "TRUE_LITERAL", "true"},
      {T::FalseLiteral, "FALSE_LITERAL", "false"},

      {T::KwLet, "KW_LET", "let"},
      {T::KwVar, "KW_VAR", "var"},
      {T::KwConst, "KW_CONST", "const"},
      {T::KwFn, "KW_FN", "fn"},
      {T::KwStruct, "KW_STRUCT", "struct"},
      {T::KwEnum, "KW_ENUM", "enum"},
      {T::KwImpl, "KW_IMPL", "impl"},
      {T::KwIf, "KW_IF", "if"},
      {T::KwElif, "KW_ELIF", "elif"},
      {T::KwElse, "KW_ELSE", "else"},
      {T::KwWhile, "KW_WHILE", "while"},
      {T::KwLoop, "KW_LOOP", "loop"},
      {T::KwFor, "KW_FOR", "for"},
      {T::KwIn, "KW_IN", "in"},
      {T::KwMatch, "KW_MATCH", "match"},
      {T::KwReturn, "KW_RETURN", "return"},
      {T::KwBreak, "KW_BREAK", "break"},
      {T::KwContinue, "KW_CONTINUE", "continue"},
      {T::KwSelf, "KW_SELF", "self"},
      {T::KwAs, "KW_AS", "as"},

      {T::TypeI32, "TYPE_I32", "i32"},
      {T::TypeU32, "TYPE_U32", "u32"},
      {T::TypeI64, "TYPE_I64", "i64"},
      {T::TypeF64, "TYPE_F64", "f64"},
      {T::TypeBool, "TYPE_BOOL", "bool"},
      {T::TypeChar, "TYPE_CHAR", "char"},
      {T::TypeStr, "TYPE_STR", "str"},
      {T::TypeList, "TYPE_LIST", "list"},
      {T::TypeDict, "TYPE_DICT", "dict"},

      {T::Plus, "PLUS", "+"},
      {T::Minus, "MINUS", "-"},
      {T::Star, "STAR", "*"},
      {T::Slash, "SLASH", "/"},
      {T::Percent, "PERCENT", "%"},
      {T::EqualEqual, "EQUAL_EQUAL", "=="},
      {T::BangEqual, "BANG_EQUAL", "!="},
      {T::Less, "LESS", "<"},
      {T::LessEqual, "LESS_EQUAL", "<="},
      {T::Greater, "GREATER", ">"},
      {T::GreaterEqual, "GREATER_EQUAL", ">="},
      {T::AndAnd, "AND_AND", "&&"},
      {T::OrOr, "OR_OR", "||"},
      {T::Bang, "BANG", "!"},
      {T::Assign, "ASSIGN", "="},
      {T::PlusAssign, "PLUS_ASSIGN", "+="},
      {T::MinusAssign, "MINUS_ASSIGN", "-="},
      {T::StarAssign, "STAR_ASSIGN", "*="},
      {T::SlashAssign, "SLASH_ASSIGN", "/="},
      {T::PercentAssign, "PERCENT_ASSIGN", "%="},
      {T::Colon, "COLON", ":"},
      {T::Arrow, "ARROW", "->"},
      {T::FatArrow, "FAT_ARROW", "=>"},
      {T::Range, "RANGE", ".."},
      {T::RangeInclusive, "RANGE_INCLUSIVE", "..="},

      {T::LeftParen, "LPAREN", "("},
      {T::RightParen, "RPAREN", ")"},
      {T::LeftBracket, "LBRACKET", "["},
      {T::RightBracket, "RBRACKET", "]"},
      {T::LeftBrace, "LBRACE", "{"},
      {T::RightBrace, "RBRACE", "}"},
      {T::Comma, "COMMA", ","},
      {T::Semicolon, "SEMICOLON", ";"},
      {T::Dot, "DOT", "."},
      {T::DoubleColon, "DOUBLE_COLON", "::"},
      {T::Pipe, "PIPE", "|"},
    };

    constexpr auto names = []
    {
      std::array<std::string_view, static_cast<std::size_t>(T::Count)> result{};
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
