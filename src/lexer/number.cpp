#include "lexer/lexer.hpp"

bool Lexer::isDigit(char c)
{
    return c >= '0' && c <= '9';
}

Token Lexer::scanNumber()
{
    const Cursor start = cursor;
    while (isDigit(peek()))
        advance();

    if (cursor.offset - start.offset > 1 && sourceCode[start.offset] == '0')
        fail(start, "leading-zero integer literal");
    if (isIdentifierStart(peek()))
        fail(start, "invalid identifier starting with a digit");
    return makeToken(LexerType::INTEGER_LITERAL, start);
}
