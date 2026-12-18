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
    END_OF_FILE,
    IDENTIFIER,
    INTEGER_LITERAL,
    FLOAT_LITERAL,
    CHAR_LITERAL,
    STRING_LITERAL,
    TUPLE_INDEX,

    // 通配符与布尔字面量
    WILDCARD,
    TRUE_LITERAL,
    FALSE_LITERAL,

    // 关键字
    KW_LET,
    KW_VAR,
    KW_CONST,
    KW_FN,
    KW_STRUCT,
    KW_ENUM,
    KW_IMPL,
    KW_IF,
    KW_ELIF,
    KW_ELSE,
    KW_WHILE,
    KW_LOOP,
    KW_FOR,
    KW_IN,
    KW_MATCH,
    KW_RETURN,
    KW_BREAK,
    KW_CONTINUE,
    KW_SELF,
    KW_AS,

    // 内建类型
    TYPE_I32,
    TYPE_U32,
    TYPE_I64,
    TYPE_F64,
    TYPE_BOOL,
    TYPE_CHAR,
    TYPE_STR,
    TYPE_LIST,
    TYPE_DICT,

    // 运算符
    PLUS,
    MINUS,
    STAR,
    SLASH,
    PERCENT,
    EQUAL_EQUAL,
    BANG_EQUAL,
    LESS,
    LESS_EQUAL,
    GREATER,
    GREATER_EQUAL,
    AND_AND,
    OR_OR,
    BANG,
    ASSIGN,
    PLUS_ASSIGN,
    MINUS_ASSIGN,
    STAR_ASSIGN,
    SLASH_ASSIGN,
    PERCENT_ASSIGN,
    COLON,
    ARROW,
    FAT_ARROW,
    RANGE,
    RANGE_INCLUSIVE,

    // 分隔符
    LPAREN,
    RPAREN,
    LBRACKET,
    RBRACKET,
    LBRACE,
    RBRACE,
    COMMA,
    SEMICOLON,
    DOT,
    DOUBLE_COLON,
    PIPE,

    // 枚举上界，不作为词法单元返回。
    COUNT
  };

  std::string_view tokenTypeName(TokenType type);
  std::optional<TokenType> fixedTokenType(std::string_view spelling);

  struct Token
  {
    TokenType type;
    std::string lexeme;
    SourceRange range;
  };
}
