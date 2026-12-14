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

class Lexer
{
public:
    Lexer(const std::string& code);
    Token getNextToken();
    bool isEndOfFile() const;

private:
    std::string sourceCode;
    std::size_t currentIndex;
    std::size_t currentLine;
    std::size_t currentColumn;

    void Advance();
    Token CreateToken(LexerType type, const std::string& value,
                      std::size_t line, std::size_t column);
};
