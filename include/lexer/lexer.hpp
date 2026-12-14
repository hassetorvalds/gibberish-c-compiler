#pragma once

#include "lexer/token.hpp"

#include <cstddef>
#include <string>

class Lexer
{
public:
    Lexer(const std::string& code);
    Token getNextToken();
    bool isEndOfFile() const;

private:
    struct Cursor
    {
        std::size_t offset = 0;
        std::size_t line = 1;
        std::size_t column = 1;
    };

    std::string sourceCode;
    Cursor cursor;

    char peek(std::size_t ahead = 0) const;
    void advance();
    Token makeToken(LexerType type, Cursor start) const;
    [[noreturn]] static void fail(Cursor start, const std::string& message);

    static bool isIdentifierStart(char c);
    static bool isDigit(char c);
    void skipTrivia();
    Token scanIdentifier();
    Token scanNumber();
    Token scanSymbol();
};
