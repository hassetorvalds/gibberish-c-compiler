#include "lexer/lexer.hpp"

#include <string_view>

Token Lexer::scanSymbol()
{
    constexpr std::string_view delimiters = "(){};";
    constexpr std::string_view singleOperators = "+-*/%=!<>";
    constexpr std::string_view doubleOperators[] = {"==", "!=", "<=", ">=", "&&", "||"};

    const Cursor start = cursor;
    const char c = peek();
    if (delimiters.find(c) != std::string_view::npos)
    {
        advance();
        return makeToken(LexerType::DELIMITER, start);
    }

    if ((c == '+' || c == '-') && peek(1) == c)
        fail(start, "unsupported operator " + std::string(2, c));

    for (const auto op : doubleOperators)
    {
        if (c == op[0] && peek(1) == op[1])
        {
            advance();
            advance();
            return makeToken(LexerType::OPERATOR, start);
        }
    }

    if (c == '&' || c == '|')
        fail(start, "unsupported operator " + std::string(1, c));
    if (singleOperators.find(c) == std::string_view::npos)
        fail(start, "illegal character '" + std::string(1, c) + "'");

    advance();
    return makeToken(LexerType::OPERATOR, start);
}
