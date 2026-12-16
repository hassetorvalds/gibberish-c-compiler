#include "parser/token_stream.hpp"

#include "common/diagnostic.hpp"

#include <algorithm>
#include <stdexcept>

namespace gibc::parser
{
  TokenStream::TokenStream(const std::vector<Token> &tokens) : tokens(tokens)
  {
    if (tokens.empty() || tokens.back().type != TokenType::END_OF_FILE ||
        std::any_of(tokens.begin(), tokens.end() - 1, [](const Token &token)
                    { return token.type == TokenType::END_OF_FILE; }))
      throw std::invalid_argument("TokenStream requires exactly one EOF at the end");
  }

  const Token &TokenStream::peek(std::size_t ahead) const
  {
    if (ahead >= tokens.size() - index)
      return tokens.back();
    return tokens[index + ahead];
  }

  bool TokenStream::atEnd() const
  {
    return check(TokenType::END_OF_FILE);
  }

  bool TokenStream::check(TokenType type) const
  {
    return peek().type == type;
  }

  const Token &TokenStream::advance()
  {
    const Token &current = peek();
    if (!atEnd())
      ++index;
    return current;
  }

  bool TokenStream::match(TokenType type)
  {
    if (!check(type))
      return false;
    advance();
    return true;
  }

  const Token &TokenStream::expect(TokenType type)
  {
    if (!check(type))
      throw Diagnostic(Stage::Parser, peek().range.begin,
                       "expected " + std::string(tokenTypeName(type)) + ", got " +
                         std::string(tokenTypeName(peek().type)));
    return advance();
  }
}
