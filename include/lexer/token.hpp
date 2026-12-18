#pragma once

#include "utils/source.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace gibc::lexer
{
  enum class TokenType
  {
    // 无固定拼写的 Token 和 EOF
    EndOfFile,
    Identifier,
    IntegerLiteral,
    FloatLiteral,
    CharLiteral,
    StringLiteral,
    TupleIndex,

    // 通配符与布尔字面量
    Wildcard,
    TrueLiteral,
    FalseLiteral,

    // 关键字
    KwLet,
    KwVar,
    KwConst,
    KwFn,
    KwStruct,
    KwEnum,
    KwImpl,
    KwIf,
    KwElif,
    KwElse,
    KwWhile,
    KwLoop,
    KwFor,
    KwIn,
    KwMatch,
    KwReturn,
    KwBreak,
    KwContinue,
    KwSelf,
    KwAs,

    // 内建类型
    TypeI32,
    TypeU32,
    TypeI64,
    TypeF64,
    TypeBool,
    TypeChar,
    TypeStr,
    TypeList,
    TypeDict,

    // 运算符
    Plus,
    Minus,
    Star,
    Slash,
    Percent,
    EqualEqual,
    BangEqual,
    Less,
    LessEqual,
    Greater,
    GreaterEqual,
    AndAnd,
    OrOr,
    Bang,
    Assign,
    PlusAssign,
    MinusAssign,
    StarAssign,
    SlashAssign,
    PercentAssign,
    Colon,
    Arrow,
    FatArrow,
    Range,
    RangeInclusive,

    // 分隔符
    LeftParen,
    RightParen,
    LeftBracket,
    RightBracket,
    LeftBrace,
    RightBrace,
    Comma,
    Semicolon,
    Dot,
    DoubleColon,
    Pipe,

    // 枚举上界
    Count
  };

  struct Token
  {
    TokenType type;
    std::string lexeme;
    SourceRange range;
  };

  struct FixedToken
  {
    TokenType type;
    std::string_view spelling;
  };

  std::string_view tokenTypeName(TokenType type);

  // 标识符按完整拼写查找，符号按最长前缀匹配。
  std::optional<TokenType> fixedTokenType(std::string_view spelling);
  std::optional<FixedToken> longestFixedToken(std::string_view text);
}
