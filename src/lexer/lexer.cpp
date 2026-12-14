#include "lexer/lexer.hpp"

#include <stdexcept>

Lexer::Lexer(const std::string& code) : sourceCode(code) {}

bool Lexer::isEndOfFile() const
{
    return cursor.offset >= sourceCode.size();
}

char Lexer::peek(std::size_t ahead) const
{
    if (ahead >= sourceCode.size() - cursor.offset)
        return '\0';
    return sourceCode[cursor.offset + ahead];
}

void Lexer::advance()
{
    if (isEndOfFile())
        return;

    const char c = sourceCode[cursor.offset++];
    if (c == '\r' || c == '\n')
    {
        // CRLF 占两个字节，行号只增加一次。
        if (c == '\r' && peek() == '\n')
            ++cursor.offset;
        ++cursor.line;
        cursor.column = 1;
    }
    else
    {
        ++cursor.column;
    }
}

Token Lexer::makeToken(LexerType type, Cursor start) const
{
    return {type, sourceCode.substr(start.offset, cursor.offset - start.offset),
            start.line, start.column};
}

void Lexer::fail(Cursor start, const std::string& message)
{
    throw std::runtime_error(message + " at " + std::to_string(start.line) +
                             ":" + std::to_string(start.column));
}

Token Lexer::getNextToken()
{
    skipTrivia();
    if (isEndOfFile())
        return makeToken(LexerType::END_OF_FILE, cursor);
    if (isIdentifierStart(peek()))
        return scanIdentifier();
    if (isDigit(peek()))
        return scanNumber();
    return scanSymbol();
}
