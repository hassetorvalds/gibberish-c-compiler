#include "lexer/lexer.hpp"

void Lexer::skipTrivia()
{
    while (!isEndOfFile())
    {
        const char c = peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
        {
            advance();
            continue;
        }

        if (c != '/' || (peek(1) != '/' && peek(1) != '*'))
            return;

        const Cursor start = cursor;
        const bool lineComment = peek(1) == '/';
        advance();
        advance();
        if (lineComment)
        {
            while (!isEndOfFile() && peek() != '\r' && peek() != '\n')
                advance();
            continue;
        }

        while (peek() != '*' || peek(1) != '/')
        {
            if (isEndOfFile())
                fail(start, "unterminated block comment");
            advance();
        }
        advance();
        advance();
    }
}
