#include "semantic/symbol_table.hpp"

#include "utils/diagnostic.hpp"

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

  void SymbolTable::declare(ast::Name &name, SymbolKind kind, ast::SimpleType type)
  {
    const auto [entry, inserted] = scopes.back().emplace(name.text, Symbol{nextId, name.range, kind, type});
    if (!inserted)
    {
      const auto previous = entry->second.declaration.begin;
      throw Diagnostic(Stage::Semantic, name.range.begin,
                       "duplicate declaration of '" + name.text + "', first declared at " +
                         std::to_string(previous.line) + ":" + std::to_string(previous.column));
    }
    name.symbol = nextId++;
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
