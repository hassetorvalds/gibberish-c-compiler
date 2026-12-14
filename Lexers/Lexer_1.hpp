#pragma once
#include <iostream>
#include <stdexcept>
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

typedef struct Token
{
    LexerType type;
    std::string value;
    size_t line;
    size_t column;
} Token;

class Lexer{
    private:
        std::string sourceCode;
        size_t currentIndex;
        size_t currentLine;
        size_t currentColumn;

        void Advance();
        Token CreateToken(LexerType type, const std::string& value,
                          size_t line, size_t column);

    public:
        Lexer(const std::string& code);
        Token getNextToken();
        bool isEndOfFile() const;
};

Lexer::Lexer(const std::string& code)
    : sourceCode(code), currentIndex(0), currentLine(1), currentColumn(1) {}

void Lexer::Advance()
{
    if (currentIndex >= sourceCode.size())
        return;

    char c = sourceCode[currentIndex++];
    if (c == '\n')
    {
        if (currentIndex < 2 || sourceCode[currentIndex - 2] != '\r')
        {
            ++currentLine;
            currentColumn = 1;
        }
    }
    else if (c == '\r')
    {
        ++currentLine;
        currentColumn = 1;
    }
    else
    {
        ++currentColumn;
    }
}

Token Lexer::CreateToken(LexerType type, const std::string& value,
                         size_t line, size_t column)
{
    Token token;
    token.type = type;
    token.value = value;
    token.line = line;
    token.column = column;
    return token;
}

Token Lexer::getNextToken()
{
    while (currentIndex < sourceCode.size())
    {
        char c = sourceCode[currentIndex];

        if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
        {
            Advance();
            continue;
        }

        size_t tokenLine = currentLine;
        size_t tokenColumn = currentColumn;

        if (c == '/' && currentIndex + 1 < sourceCode.size() &&
            sourceCode[currentIndex + 1] == '/')
        {
            Advance();
            Advance();
            while (currentIndex < sourceCode.size() &&
                   sourceCode[currentIndex] != '\n' &&
                   sourceCode[currentIndex] != '\r')
            {
                Advance();
            }
            continue;
        }

        if (c == '/' && currentIndex + 1 < sourceCode.size() &&
            sourceCode[currentIndex + 1] == '*')
        {
            Advance();
            Advance();
            bool closed = false;

            while (currentIndex < sourceCode.size())
            {
                if (currentIndex + 1 < sourceCode.size() &&
                    sourceCode[currentIndex] == '*' &&
                    sourceCode[currentIndex + 1] == '/')
                {
                    Advance();
                    Advance();
                    closed = true;
                    break;
                }
                Advance();
            }

            if (!closed)
                throw std::runtime_error(
                    "unterminated block comment at " +
                    std::to_string(tokenLine) + ":" +
                    std::to_string(tokenColumn));
            continue;
        }

        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_')
        {
            std::string value;
            do
            {
                value += sourceCode[currentIndex];
                Advance();
            } while (currentIndex < sourceCode.size() &&
                     ((sourceCode[currentIndex] >= 'A' &&
                       sourceCode[currentIndex] <= 'Z') ||
                      (sourceCode[currentIndex] >= 'a' &&
                       sourceCode[currentIndex] <= 'z') ||
                      (sourceCode[currentIndex] >= '0' &&
                       sourceCode[currentIndex] <= '9') ||
                      sourceCode[currentIndex] == '_'));

            if (value == "int" || value == "if" || value == "else" ||
                value == "while" || value == "for" || value == "break" ||
                value == "continue" || value == "return")
            {
                return CreateToken(LexerType::KEYWORD, value,
                                   tokenLine, tokenColumn);
            }
            return CreateToken(LexerType::IDENTIFIER, value,
                               tokenLine, tokenColumn);
        }

        if (c >= '0' && c <= '9')
        {
            std::string value;
            do
            {
                value += sourceCode[currentIndex];
                Advance();
            } while (currentIndex < sourceCode.size() &&
                     sourceCode[currentIndex] >= '0' &&
                     sourceCode[currentIndex] <= '9');

            if (value.size() > 1 && value.front() == '0')
                throw std::runtime_error(
                    "leading-zero integer literal at " +
                    std::to_string(tokenLine) + ":" +
                    std::to_string(tokenColumn));

            if (currentIndex < sourceCode.size())
            {
                char next = sourceCode[currentIndex];
                if ((next >= 'A' && next <= 'Z') ||
                    (next >= 'a' && next <= 'z') || next == '_')
                {
                    throw std::runtime_error(
                        "invalid identifier starting with a digit at " +
                        std::to_string(tokenLine) + ":" +
                        std::to_string(tokenColumn));
                }
            }

            return CreateToken(LexerType::INTEGER_LITERAL, value,
                               tokenLine, tokenColumn);
        }

        if (c == '+' || c == '-' || c == '*' || c == '%' ||
            c == '=' || c == '!' || c == '<' || c == '>' ||
            c == '&' || c == '|')
        {
            if (c == '+' || c == '-')
            {
                if (currentIndex + 1 < sourceCode.size() &&
                    sourceCode[currentIndex + 1] == c)
                {
                    throw std::runtime_error(
                        "unsupported operator " + std::string(2, c) +
                        " at " + std::to_string(tokenLine) + ":" +
                        std::to_string(tokenColumn));
                }
            }

            std::string value(1, c);
            Advance();

            if (currentIndex < sourceCode.size())
            {
                char next = sourceCode[currentIndex];
                if ((c == '=' || c == '!' || c == '<' || c == '>') &&
                    next == '=')
                {
                    value += next;
                    Advance();
                }
                else if (c == '&' && next == '&')
                {
                    value += next;
                    Advance();
                }
                else if (c == '|' && next == '|')
                {
                    value += next;
                    Advance();
                }
            }

            if (value.size() == 1 &&
                (c == '&' || c == '|'))
            {
                throw std::runtime_error(
                    "unsupported operator " + value +
                    " at " + std::to_string(tokenLine) + ":" +
                    std::to_string(tokenColumn));
            }

            return CreateToken(LexerType::OPERATOR, value,
                               tokenLine, tokenColumn);
        }

        if (c == '/' || c == '(' || c == ')' ||
            c == '{' || c == '}' || c == ';')
        {
            std::string value(1, c);
            Advance();
            LexerType type = c == '/' ? LexerType::OPERATOR
                                      : LexerType::DELIMITER;
            return CreateToken(type, value, tokenLine, tokenColumn);
        }

        throw std::runtime_error(
            "illegal character '" + std::string(1, c) +
            "' at " + std::to_string(tokenLine) + ":" +
            std::to_string(tokenColumn));
    }

    return CreateToken(LexerType::END_OF_FILE, "",
                       currentLine, currentColumn);
}

bool Lexer::isEndOfFile() const
{
    return currentIndex >= sourceCode.size();
}