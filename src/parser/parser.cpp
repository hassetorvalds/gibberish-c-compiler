#include "parser_impl.hpp"

#include "common/diagnostic.hpp"

namespace gibc::parser
{
  using namespace ast;

  Program parse(const std::vector<Token> &tokens)
  {
    return Parser(tokens).program();
  }

  void Parser::expected(const char *what) const
  {
    throw Diagnostic(Stage::Parser, peek().range.begin,
                     std::string("expected ") + what + ", got " + std::string(tokenTypeName(peek().type)));
  }

  Name Parser::name()
  {
    const auto &token = expect(T::IDENTIFIER);
    return {token.lexeme, token.range};
  }

  QualifiedPath Parser::path(Name owner)
  {
    const auto start = owner.range.begin;
    expect(T::DOUBLE_COLON);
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
    if (check(T::KW_FN))
      return std::make_unique<FnItem>(function(false));

    if (match(T::KW_STRUCT))
    {
      auto result = std::make_unique<StructItem>(name());
      expect(T::LBRACE);
      result->fields = typeFields(T::RBRACE);
      result->range = rangeFrom(start);
      return result;
    }
    if (match(T::KW_ENUM))
    {
      auto result = std::make_unique<EnumItem>(name());
      expect(T::LBRACE);
      commaList(T::RBRACE,
                [&]
                {
                  const auto begin = peek().range.begin;
                  result->variants.push_back({name(), payloadType(), rangeFrom(begin)});
                });
      result->range = rangeFrom(start);
      return result;
    }
    if (match(T::KW_IMPL))
    {
      auto result = std::make_unique<ImplItem>(name());
      expect(T::LBRACE);
      while (check(T::KW_FN))
        result->functions.push_back(function(true));
      expect(T::RBRACE);
      result->range = rangeFrom(start);
      return result;
    }
    expected("fn, struct, enum or impl");
  }

  FnItem Parser::function(bool inImpl)
  {
    const auto start = expect(T::KW_FN).range.begin;
    FnItem fn(name());
    expect(T::LPAREN);
    commaList(T::RPAREN,
              [&]
              {
                const auto begin = peek().range.begin;
                const bool isMutable = match(T::KW_VAR);
                if (inImpl && !fn.receiver && fn.params.empty() && match(T::KW_SELF))
                {
                  fn.receiver = Receiver{isMutable, rangeFrom(begin)};
                  return;
                }
                auto param = name();
                expect(T::COLON);
                fn.params.push_back({std::move(param), type(), isMutable, rangeFrom(begin)});
              });
    if (match(T::ARROW))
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
             expect(T::COLON);
             result.push_back({std::move(field), type(), rangeFrom(start)});
           });
    return result;
  }

  std::unique_ptr<VariantPayloadType> Parser::payloadType()
  {
    const auto start = peek().range.begin;
    if (match(T::PIPE))
    {
      auto result = std::make_unique<RecordType>();
      result->fields = typeFields(T::PIPE);
      result->range = rangeFrom(start);
      return result;
    }
    expect(T::LPAREN);
    auto result = std::make_unique<TupleType>();
    if (!match(T::RPAREN))
    {
      result->elements.push_back(type());
      expect(T::COMMA);
      commaList(T::RPAREN,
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
    if (check(T::IDENTIFIER))
      return std::make_unique<NamedType>(name());
    if (check(T::LPAREN) && peek(1).type == T::RPAREN)
    {
      advance();
      advance();
      return std::make_unique<BuiltinType>(SimpleType::Unit, rangeFrom(start));
    }
    if (check(T::LPAREN) || check(T::PIPE))
      return payloadType();

    if (check(T::TYPE_LIST) || check(T::TYPE_DICT))
    {
      const bool dict = advance().type == T::TYPE_DICT;
      expect(T::LESS);
      auto first = type();
      TypePtr value;
      if (dict)
      {
        expect(T::COMMA);
        value = type();
      }
      match(T::COMMA);
      expectTypeClose();
      if (dict)
        return std::make_unique<DictType>(std::move(first), std::move(value), rangeFrom(start));
      return std::make_unique<ListType>(std::move(first), rangeFrom(start));
    }

    SimpleType kind;
    switch (peek().type)
    {
    case T::TYPE_I32:
      kind = SimpleType::I32;
      break;
    case T::TYPE_U32:
      kind = SimpleType::U32;
      break;
    case T::TYPE_I64:
      kind = SimpleType::I64;
      break;
    case T::TYPE_F64:
      kind = SimpleType::F64;
      break;
    case T::TYPE_BOOL:
      kind = SimpleType::Bool;
      break;
    case T::TYPE_CHAR:
      kind = SimpleType::Char;
      break;
    case T::TYPE_STR:
      kind = SimpleType::Str;
      break;
    default:
      expected("type");
    }
    return std::make_unique<BuiltinType>(kind, advance().range);
  }
}
