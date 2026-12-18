#pragma once

#include "common/source.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace gibc::ast
{
  // 名称解析前 symbol 为空。保留标识符本身的位置，便于精确诊断。
  using SymbolId = std::size_t;

  struct Name
  {
    std::string text;
    SourceRange range;
    std::optional<SymbolId> symbol = std::nullopt;
  };

  struct QualifiedPath
  {
    Name owner;
    Name member;
    SourceRange range;
  };

  // 类型标注保留语法结构，供后续名称解析和类型检查使用。
  struct Type;
  struct Field;

  enum class SimpleType
  {
    I32,
    U32,
    I64,
    F64,
    Bool,
    Char,
    Str,
    Unit
  };

  struct NamedType
  {
    Name name;
  };

  struct ListType
  {
    std::unique_ptr<Type> element;
  };

  struct DictType
  {
    std::unique_ptr<Type> key;
    std::unique_ptr<Type> value;
  };

  struct TupleType
  {
    std::vector<Type> elements;
  };

  struct RecordType
  {
    std::vector<Field> fields;
  };

  struct Type
  {
    std::variant<SimpleType, NamedType, ListType, DictType, TupleType, RecordType> node;
    SourceRange range;
  };

  struct Field
  {
    Name name;
    Type type;
    SourceRange range;
  };

  // 整数字面量只存绝对值。-2^63 的绝对值超出 int64_t，负号由外层节点表示。
  struct IntegerLiteral
  {
    std::uint64_t value;
    SourceRange range;
  };

  struct FloatLiteral
  {
    double value;
    SourceRange range;
  };

  struct BoolLiteral
  {
    bool value;
    SourceRange range;
  };

  struct CharLiteral
  {
    char32_t value;
    SourceRange range;
  };

  struct StringLiteral
  {
    std::string value; // 解码后的 UTF-8
    SourceRange range;
  };

  struct UnitLiteral
  {
    SourceRange range;
  };
}
