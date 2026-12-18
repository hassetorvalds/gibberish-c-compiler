#include "parser_impl.hpp"

namespace gibc::parser
{
  using namespace ast;

  Program parse(const std::vector<lexer::Token> &tokens)
  {
    return Parser(tokens).program();
  }

  Name Parser::name()
  {
    const auto &token = stream.expect(T::Identifier);
    return {token.lexeme, token.range};
  }

  QualifiedPath Parser::path(Name owner)
  {
    const auto start = owner.range.begin;
    stream.expect(T::DoubleColon);
    auto member = name();
    return {std::move(owner), std::move(member), stream.rangeFrom(start)};
  }

  Program Parser::program()
  {
    Program result{};
    result.range.begin = stream.position();
    while (!stream.atEnd())
      result.items.push_back(item());
    result.range.end = stream.peek().range.end;
    return result;
  }

  ItemPtr Parser::item()
  {
    const auto start = stream.position();
    if (stream.check(T::KwFn))
      return std::make_unique<FnItem>(function(false));

    if (stream.match(T::KwStruct))
    {
      auto result = std::make_unique<StructItem>(name());
      stream.expect(T::LeftBrace);
      result->fields = typeFields(T::RightBrace);
      result->range = stream.rangeFrom(start);
      return result;
    }
    if (stream.match(T::KwEnum))
    {
      auto result = std::make_unique<EnumItem>(name());
      stream.expect(T::LeftBrace);
      commaList(T::RightBrace,
                [&]
                {
                  const auto begin = stream.position();
                  result->variants.push_back({name(), payloadType(), stream.rangeFrom(begin)});
                });
      result->range = stream.rangeFrom(start);
      return result;
    }
    if (stream.match(T::KwImpl))
    {
      auto result = std::make_unique<ImplItem>(name());
      stream.expect(T::LeftBrace);
      while (stream.check(T::KwFn))
        result->functions.push_back(function(true));
      stream.expect(T::RightBrace);
      result->range = stream.rangeFrom(start);
      return result;
    }
    stream.expected("fn, struct, enum or impl");
  }

  FnItem Parser::function(bool inImpl)
  {
    const auto start = stream.expect(T::KwFn).range.begin;
    FnItem fn(name());
    stream.expect(T::LeftParen);
    commaList(T::RightParen,
              [&]
              {
                const auto begin = stream.position();
                const bool isMutable = stream.match(T::KwVar);
                if (inImpl && !fn.receiver && fn.params.empty() && stream.match(T::KwSelf))
                {
                  fn.receiver = Receiver{isMutable, stream.rangeFrom(begin)};
                  return;
                }
                auto param = name();
                stream.expect(T::Colon);
                fn.params.push_back({std::move(param), type(), isMutable, stream.rangeFrom(begin)});
              });
    if (stream.match(T::Arrow))
      fn.returnType = type();
    fn.body = block();
    fn.range = stream.rangeFrom(start);
    return fn;
  }

  std::vector<Field> Parser::typeFields(T close)
  {
    std::vector<Field> result;
    fields(close,
           [&]
           {
             const auto start = stream.position();
             auto field = name();
             stream.expect(T::Colon);
             result.push_back({std::move(field), type(), stream.rangeFrom(start)});
           });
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
      commaList(T::RightParen,
                [&]
                {
                  result->elements.push_back(type());
                });
    }
    result->range = stream.rangeFrom(start);
    return result;
  }

  TypePtr Parser::type()
  {
    const auto start = stream.position();
    if (stream.check(T::Identifier))
      return std::make_unique<NamedType>(name());
    if (stream.check(T::LeftParen) && stream.peek(1).type == T::RightParen)
    {
      stream.advance();
      stream.advance();
      return std::make_unique<BuiltinType>(SimpleType::Unit, stream.rangeFrom(start));
    }
    if (stream.check(T::LeftParen) || stream.check(T::Pipe))
      return payloadType();

    if (stream.check(T::TypeList) || stream.check(T::TypeDict))
    {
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

    SimpleType kind;
    switch (stream.peek().type)
    {
    case T::TypeI32:
      kind = SimpleType::I32;
      break;
    case T::TypeU32:
      kind = SimpleType::U32;
      break;
    case T::TypeI64:
      kind = SimpleType::I64;
      break;
    case T::TypeF64:
      kind = SimpleType::F64;
      break;
    case T::TypeBool:
      kind = SimpleType::Bool;
      break;
    case T::TypeChar:
      kind = SimpleType::Char;
      break;
    case T::TypeStr:
      kind = SimpleType::Str;
      break;
    default:
      stream.expected("type");
    }
    return std::make_unique<BuiltinType>(kind, stream.advance().range);
  }
}
