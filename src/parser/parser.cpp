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
    const auto &token = expect(T::Identifier);
    return {token.lexeme, token.range};
  }

  QualifiedPath Parser::path(Name owner)
  {
    const auto start = owner.range.begin;
    expect(T::DoubleColon);
    auto member = name();
    return {std::move(owner), std::move(member), rangeFrom(start)};
  }

  Program Parser::program()
  {
    Program result{};
    result.range.begin = peek().range.begin;
    while (!atEnd())
      result.items.push_back(item());
    result.range.end = peek().range.end;
    return result;
  }

  ItemPtr Parser::item()
  {
    const auto start = peek().range.begin;
    if (check(T::KwFn))
      return std::make_unique<FnItem>(function(false));

    if (match(T::KwStruct))
    {
      auto result = std::make_unique<StructItem>(name());
      expect(T::LeftBrace);
      result->fields = typeFields(T::RightBrace);
      result->range = rangeFrom(start);
      return result;
    }
    if (match(T::KwEnum))
    {
      auto result = std::make_unique<EnumItem>(name());
      expect(T::LeftBrace);
      commaList(T::RightBrace,
                [&]
                {
                  const auto begin = peek().range.begin;
                  result->variants.push_back({name(), payloadType(), rangeFrom(begin)});
                });
      result->range = rangeFrom(start);
      return result;
    }
    if (match(T::KwImpl))
    {
      auto result = std::make_unique<ImplItem>(name());
      expect(T::LeftBrace);
      while (check(T::KwFn))
        result->functions.push_back(function(true));
      expect(T::RightBrace);
      result->range = rangeFrom(start);
      return result;
    }
    expected("fn, struct, enum or impl");
  }

  FnItem Parser::function(bool inImpl)
  {
    const auto start = expect(T::KwFn).range.begin;
    FnItem fn(name());
    expect(T::LeftParen);
    commaList(T::RightParen,
              [&]
              {
                const auto begin = peek().range.begin;
                const bool isMutable = match(T::KwVar);
                if (inImpl && !fn.receiver && fn.params.empty() && match(T::KwSelf))
                {
                  fn.receiver = Receiver{isMutable, rangeFrom(begin)};
                  return;
                }
                auto param = name();
                expect(T::Colon);
                fn.params.push_back({std::move(param), type(), isMutable, rangeFrom(begin)});
              });
    if (match(T::Arrow))
      fn.returnType = type();
    fn.body = block();
    fn.range = rangeFrom(start);
    return fn;
  }

  std::vector<Field> Parser::typeFields(T close)
  {
    std::vector<Field> result;
    fields(close,
           [&]
           {
             const auto start = peek().range.begin;
             auto field = name();
             expect(T::Colon);
             result.push_back({std::move(field), type(), rangeFrom(start)});
           });
    return result;
  }

  std::unique_ptr<VariantPayloadType> Parser::payloadType()
  {
    const auto start = peek().range.begin;
    if (match(T::Pipe))
    {
      auto result = std::make_unique<RecordType>();
      result->fields = typeFields(T::Pipe);
      result->range = rangeFrom(start);
      return result;
    }
    expect(T::LeftParen);
    auto result = std::make_unique<TupleType>();
    if (!match(T::RightParen))
    {
      result->elements.push_back(type());
      expect(T::Comma);
      commaList(T::RightParen,
                [&]
                {
                  result->elements.push_back(type());
                });
    }
    result->range = rangeFrom(start);
    return result;
  }

  TypePtr Parser::type()
  {
    const auto start = peek().range.begin;
    if (check(T::Identifier))
      return std::make_unique<NamedType>(name());
    if (check(T::LeftParen) && peek(1).type == T::RightParen)
    {
      advance();
      advance();
      return std::make_unique<BuiltinType>(SimpleType::Unit, rangeFrom(start));
    }
    if (check(T::LeftParen) || check(T::Pipe))
      return payloadType();

    if (check(T::TypeList) || check(T::TypeDict))
    {
      const bool dict = advance().type == T::TypeDict;
      expect(T::Less);
      auto first = type();
      TypePtr value;
      if (dict)
      {
        expect(T::Comma);
        value = type();
      }
      match(T::Comma);
      expectTypeClose();
      if (dict)
        return std::make_unique<DictType>(std::move(first), std::move(value), rangeFrom(start));
      return std::make_unique<ListType>(std::move(first), rangeFrom(start));
    }

    SimpleType kind;
    switch (peek().type)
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
      expected("type");
    }
    return std::make_unique<BuiltinType>(kind, advance().range);
  }
}
