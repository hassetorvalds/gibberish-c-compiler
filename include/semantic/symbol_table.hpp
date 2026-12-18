#pragma once

#include "ast/types.hpp"

#include <string>
#include <unordered_map>
#include <vector>

namespace gibc::semantic
{
  enum class SymbolKind
  {
    Function,
    Local
  };

  struct Symbol
  {
    ast::SymbolId id;
    SourceRange declaration;
    SymbolKind kind;
    ast::SimpleType type; // 局部变量的类型或函数的返回类型。
  };

  class SymbolTable
  {
  public:
    void enterScope();
    void leaveScope();

    // 仅检查当前层重名，成功后将程序内唯一的编号写回声明。
    void declare(ast::Name &name, SymbolKind kind, ast::SimpleType type);
    const Symbol *lookup(const std::string &name) const;

  private:
    using Scope = std::unordered_map<std::string, Symbol>;
    std::vector<Scope> scopes{1};
    ast::SymbolId nextId = 0;
  };
}
