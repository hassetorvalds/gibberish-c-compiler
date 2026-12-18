#pragma once

#include "ast/types.hpp"

namespace gibc::ast
{
  struct Pattern;
  struct FieldPattern;

  struct Wildcard
  {
    SourceRange range;
  };

  struct NegativePattern
  {
    std::variant<IntegerLiteral, FloatLiteral> number;
    SourceRange range;
  };

  struct TuplePattern
  {
    std::vector<Pattern> elements;
    SourceRange range;
  };

  struct RecordPattern
  {
    std::vector<FieldPattern> fields;
    SourceRange range;
  };

  struct StructPattern
  {
    Name type;
    std::vector<FieldPattern> fields;
    SourceRange range;
  };

  struct VariantPattern
  {
    QualifiedPath path;
    // E::V() 和 E::V |:| 分别对应空位置模式和空记录模式。
    std::variant<TuplePattern, RecordPattern> payload;
    SourceRange range;
  };

  // 裸名字一律引入绑定。let、var、for-in 和 match 共用这套模式。
  struct Pattern
  {
    std::variant<Wildcard, Name, IntegerLiteral, FloatLiteral, BoolLiteral, CharLiteral, StringLiteral,
                 NegativePattern, TuplePattern, RecordPattern, StructPattern, VariantPattern> node;
  };

  struct FieldPattern
  {
    Name field;
    Pattern binding; // 简写 x 展开为 x: x，字段和新绑定分别解析
    SourceRange range;
  };
}
