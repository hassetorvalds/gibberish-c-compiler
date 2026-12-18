#pragma once

#include "ir/generator.hpp"

#include <set>
#include <sstream>
#include <string>
#include <string_view>

namespace gibc::ir
{
  class FunctionEmitter
  {
  public:
    void emit(std::string_view name, const ast::Block &block, std::ostream &out);

  private:
    static std::string slotName(ast::SymbolId id);
    void statement(const ast::Stmt &stmt);
    std::string expression(const ast::Expr &expr);
    std::string checkedArithmetic(const ast::BinaryExpr &binary);

    // 栈槽统一放入入口块，初始化指令留在声明的执行位置。
    std::ostringstream slots;
    std::ostringstream body;
    std::set<std::string_view> overflowIntrinsics;
    std::size_t nextId = 0;
  };
}
