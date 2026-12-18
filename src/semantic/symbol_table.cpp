#include "semantic/symbol_table.hpp"

#include <cassert>

namespace gibc::semantic
{
  void SymbolTable::enterScope()
  {
    scopes.emplace_back();
  }

  void SymbolTable::leaveScope()
  {
    assert(scopes.size() > 1);
    scopes.pop_back();
  }

  std::pair<const Symbol &, bool> SymbolTable::insert(const std::string &name, SourceRange declaration, SymbolKind kind,
                                                      ast::SimpleType type)
  {
    const auto [entry, inserted] = scopes.back().emplace(name, Symbol{nextId, declaration, kind, type});
    if (inserted)
      ++nextId;
    return {entry->second, inserted};
  }

  const Symbol *SymbolTable::lookup(const std::string &name) const
  {
    for (auto scope = scopes.rbegin(); scope != scopes.rend(); ++scope)
    {
      const auto entry = scope->find(name);
      if (entry != scope->end())
        return &entry->second;
    }
    return nullptr;
  }
}
