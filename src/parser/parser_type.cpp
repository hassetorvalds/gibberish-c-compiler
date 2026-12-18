#include "parser_impl.hpp"

namespace gibc::parser
{
  using namespace ast;

  namespace
  {
    using T = lexer::TokenType;

    std::optional<SimpleType> simpleType(T token)
    {
      switch (token)
      {
      case T::TypeI32:
        return SimpleType::I32;
      case T::TypeU32:
        return SimpleType::U32;
      case T::TypeI64:
        return SimpleType::I64;
      case T::TypeF64:
        return SimpleType::F64;
      case T::TypeBool:
        return SimpleType::Bool;
      case T::TypeChar:
        return SimpleType::Char;
      case T::TypeStr:
        return SimpleType::Str;
      default:
        return std::nullopt;
      }
    }
  }

  std::vector<Field> Parser::typeFields(T close)
  {
    std::vector<Field> result;
    auto list = fields(close);
    while (list.next())
    {
      const auto start = stream.position();
      auto field = name();
      stream.expect(T::Colon);
      result.push_back({std::move(field), type(), stream.rangeFrom(start)});
    }
    return result;
  }

  std::unique_ptr<VariantPayloadType> Parser::payloadType()
  {
    const auto start = stream.position();
    if (stream.match(T::Pipe))
    {
      auto result = std::make_unique<RecordType>();
      result->fields = typeFields(T::Pipe);
      result->range = stream.rangeFrom(start);
      return result;
    }
    stream.expect(T::LeftParen);
    auto result = std::make_unique<TupleType>();
    if (!stream.match(T::RightParen))
    {
      result->elements.push_back(type());
      stream.expect(T::Comma);
      CommaList elements(stream, T::RightParen);
      while (elements.next())
        result->elements.push_back(type());
    }
    result->range = stream.rangeFrom(start);
    return result;
  }

  TypePtr Parser::type()
  {
    if (stream.atEnd())
      stream.expected("type");
    const auto start = stream.position();
    if (stream.check(T::Identifier))
      return std::make_unique<NamedType>(name());
    if (stream.check(T::LeftParen) && stream.check(T::RightParen, 1))
    {
      stream.advance();
      stream.advance();
      return std::make_unique<BuiltinType>(SimpleType::Unit, stream.rangeFrom(start));
    }
    if (stream.check(T::LeftParen) || stream.check(T::Pipe))
      return payloadType();

    if (stream.check(T::TypeList) || stream.check(T::TypeDict))
      return containerType();

    if (auto kind = simpleType(stream.peek().type))
      return std::make_unique<BuiltinType>(*kind, stream.advance().range);
    stream.expected("type");
  }

  TypePtr Parser::containerType()
  {
    const auto start = stream.position();
    const bool dict = stream.advance().type == T::TypeDict;
    stream.expect(T::Less);
    auto first = type();
    TypePtr value;
    if (dict)
    {
      stream.expect(T::Comma);
      value = type();
    }
    stream.match(T::Comma);
    stream.expectTypeClose();
    if (dict)
      return std::make_unique<DictType>(std::move(first), std::move(value), stream.rangeFrom(start));
    return std::make_unique<ListType>(std::move(first), stream.rangeFrom(start));
  }
}
