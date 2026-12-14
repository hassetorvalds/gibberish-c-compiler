#include "lexer/lexer.hpp"

#include <algorithm>
#include <iterator>
#include <string_view>

bool Lexer::isIdentifierStart(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}

Token Lexer::scanIdentifier()
{
    static constexpr std::string_view keywords[] = {
        "int", "if", "else", "while", "for", "break", "continue", "return"
    };

    const Cursor start = cursor;
    while (isIdentifierStart(peek()) || isDigit(peek()))
        advance();

    Token token = makeToken(LexerType::IDENTIFIER, start);
    if (std::find(std::begin(keywords), std::end(keywords), token.value) != std::end(keywords))
        token.type = LexerType::KEYWORD;
    return token;
}
