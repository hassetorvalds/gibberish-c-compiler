#include "parser/parser.hpp"

namespace gibc::parser
{
  using namespace ast;

  std::vector<FieldPattern> Parser::patternFields(T close)
  {
    std::vector<FieldPattern> result;
    auto list = fields(close);
    while (list.next())
    {
      const auto start = stream.position();
      auto field = name();
      auto binding = stream.match(T::Colon) ? pattern() : std::make_unique<BindingPattern>(field);
      result.push_back({std::move(field), std::move(binding), stream.rangeFrom(start)});
    }
    return result;
  }

  std::unique_ptr<VariantPayloadPattern> Parser::payloadPattern(PatternContext context)
  {
    const auto start = stream.position();
    if (stream.match(T::Pipe))
    {
      auto result = std::make_unique<RecordPattern>();
      result->fields = patternFields(T::Pipe);
      result->range = stream.rangeFrom(start);
      return result;
    }

    stream.expect(T::LeftParen);
    auto result = std::make_unique<TuplePattern>();
    if (context == PatternContext::Standalone || !stream.match(T::RightParen))
    {
      result->elements.push_back(pattern());
      stream.expect(T::Comma);
      CommaList elements(stream, T::RightParen);
      while (elements.next())
        result->elements.push_back(pattern());
    }
    result->range = stream.rangeFrom(start);
    return result;
  }

  PatternPtr Parser::pattern()
  {
    const auto start = stream.position();
    if (stream.match(T::Wildcard))
      return std::make_unique<WildcardPattern>(stream.rangeFrom(start));
    if (stream.match(T::Minus))
    {
      auto value = number();
      return std::make_unique<NegativePattern>(std::move(value), stream.rangeFrom(start));
    }
    if (stream.check(T::LeftParen) || stream.check(T::Pipe))
      return payloadPattern(PatternContext::Standalone);
    if (stream.check(T::Identifier))
    {
      auto id = name();
      if (stream.check(T::DoubleColon))
      {
        auto variant = path(std::move(id));
        auto payload = payloadPattern(PatternContext::Variant);
        return std::make_unique<VariantPattern>(std::move(variant), std::move(payload), stream.rangeFrom(start));
      }
      if (stream.match(T::LeftBrace))
      {
        auto result = std::make_unique<StructPattern>(std::move(id));
        result->fields = patternFields(T::RightBrace);
        result->range = stream.rangeFrom(start);
        return result;
      }
      return std::make_unique<BindingPattern>(std::move(id));
    }
    if (auto value = literal())
      return std::make_unique<LiteralPattern>(std::move(value));
    stream.expected("pattern");
  }
}
