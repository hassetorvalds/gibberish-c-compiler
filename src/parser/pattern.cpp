#include "parser_impl.hpp"

namespace gibc::parser
{
  using namespace ast;

  std::vector<FieldPattern> Parser::patternFields(T close)
  {
    std::vector<FieldPattern> result;
    fields(close,
           [&]
           {
             const auto start = peek().range.begin;
             auto field = name();
             auto binding = match(T::COLON) ? pattern() : std::make_unique<BindingPattern>(field);
             result.push_back({std::move(field), std::move(binding), rangeFrom(start)});
           });
    return result;
  }

  std::unique_ptr<VariantPayloadPattern> Parser::payloadPattern(bool variant)
  {
    const auto start = peek().range.begin;
    if (match(T::PIPE))
    {
      auto result = std::make_unique<RecordPattern>();
      result->fields = patternFields(T::PIPE);
      result->range = rangeFrom(start);
      return result;
    }

    expect(T::LPAREN);
    auto result = std::make_unique<TuplePattern>();
    if (!variant || !match(T::RPAREN))
    {
      result->elements.push_back(pattern());
      expect(T::COMMA);
      commaList(T::RPAREN,
                [&]
                {
                  result->elements.push_back(pattern());
                });
    }
    result->range = rangeFrom(start);
    return result;
  }

  PatternPtr Parser::pattern()
  {
    const auto start = peek().range.begin;
    if (match(T::WILDCARD))
      return std::make_unique<WildcardPattern>(rangeFrom(start));
    if (match(T::MINUS))
    {
      auto value = number();
      return std::make_unique<NegativePattern>(std::move(value), rangeFrom(start));
    }
    if (check(T::LPAREN) || check(T::PIPE))
      return payloadPattern(false);
    if (check(T::IDENTIFIER))
    {
      auto id = name();
      if (check(T::DOUBLE_COLON))
      {
        auto variant = path(std::move(id));
        auto payload = payloadPattern(true);
        return std::make_unique<VariantPattern>(std::move(variant), std::move(payload), rangeFrom(start));
      }
      if (match(T::LBRACE))
      {
        auto result = std::make_unique<StructPattern>(std::move(id));
        result->fields = patternFields(T::RBRACE);
        result->range = rangeFrom(start);
        return result;
      }
      return std::make_unique<BindingPattern>(std::move(id));
    }
    if (auto value = literal())
      return std::make_unique<LiteralPattern>(std::move(value));
    expected("pattern");
  }
}
