#include "parser/parser.hpp"

namespace gibc::parser
{
  using namespace ast;

  ItemPtr Parser::item()
  {
    switch (stream.peek().type)
    {
    case T::KwFn:
      return std::make_unique<FnItem>(function(FunctionScope::TopLevel));
    case T::KwStruct:
      return structItem();
    case T::KwEnum:
      return enumItem();
    case T::KwImpl:
      return implItem();
    default:
      stream.expected("fn, struct, enum or impl");
    }
  }

  ItemPtr Parser::structItem()
  {
    const auto start = stream.expect(T::KwStruct).range.begin;
    auto result = std::make_unique<StructItem>(name());
    stream.expect(T::LeftBrace);
    result->fields = typeFields(T::RightBrace);
    result->range = stream.rangeFrom(start);
    return result;
  }

  ItemPtr Parser::enumItem()
  {
    const auto start = stream.expect(T::KwEnum).range.begin;
    auto result = std::make_unique<EnumItem>(name());
    stream.expect(T::LeftBrace);
    CommaList variants(stream, T::RightBrace);
    while (variants.next())
    {
      const auto begin = stream.position();
      result->variants.push_back({name(), payloadType(), stream.rangeFrom(begin)});
    }
    result->range = stream.rangeFrom(start);
    return result;
  }

  ItemPtr Parser::implItem()
  {
    const auto start = stream.expect(T::KwImpl).range.begin;
    auto result = std::make_unique<ImplItem>(name());
    stream.expect(T::LeftBrace);
    while (stream.check(T::KwFn))
      result->functions.push_back(function(FunctionScope::Impl));
    stream.expect(T::RightBrace);
    result->range = stream.rangeFrom(start);
    return result;
  }

  FnItem Parser::function(FunctionScope scope)
  {
    const auto start = stream.expect(T::KwFn).range.begin;
    FnItem fn(name());
    stream.expect(T::LeftParen);
    CommaList params(stream, T::RightParen);
    while (params.next())
    {
      const auto begin = stream.position();
      const bool isMutable = stream.match(T::KwVar);
      if (scope == FunctionScope::Impl && !fn.receiver && fn.params.empty() && stream.match(T::KwSelf))
      {
        fn.receiver = Receiver{isMutable, stream.rangeFrom(begin)};
        continue;
      }

      auto param = name();
      stream.expect(T::Colon);
      fn.params.push_back({std::move(param), type(), isMutable, stream.rangeFrom(begin)});
    }
    if (stream.match(T::Arrow))
      fn.returnType = type();
    fn.body = block();
    fn.range = stream.rangeFrom(start);
    return fn;
  }
}
