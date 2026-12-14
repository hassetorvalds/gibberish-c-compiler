#pragma once

#include <cstddef>
#include <string>

enum class LexerType
{
    END_OF_FILE,
    IDENTIFIER,
    INTEGER_LITERAL,
    KEYWORD,
    OPERATOR,
    WHITESPACE,
    DELIMITER,
    BLOCK_COMMENT,
    LINE_COMMENT,
    UNKNOWN
};

struct Token
{
    LexerType type;
    std::string value;
    std::size_t line;
    std::size_t column;
};
