#include "generator_impl.hpp"

#include <stdexcept>

namespace gibc::ir
{
  std::string FunctionEmitter::slotName(ast::SymbolId id)
  {
    return "%slot." + std::to_string(id);
  }

  void FunctionEmitter::statement(const ast::Stmt &stmt)
  {
    const auto *decl = dynamic_cast<const ast::DeclStmt *>(&stmt);
    if (!decl || decl->kind != ast::BindingKind::Let)
      throw std::logic_error("unsupported statement in IR generation");
    const auto *binding = dynamic_cast<const ast::BindingPattern *>(decl->pattern.get());
    if (!binding)
      throw std::logic_error("expected a single binding in IR generation");

    const auto slot = slotName(binding->name.symbol.value());
    const auto value = expression(*decl->initializer);
    slots << "  " << slot << " = alloca i32\n";
    body << "  store i32 " << value << ", ptr " << slot << '\n';
  }
}
