#include "ir/generator.hpp"

// TODO 按 docs/ir.md 生成 LLVM IR 模块文本，管理类型、符号、基本块和运行时声明。
// 函数入口统一分配局部栈槽，生成平台 main 包装器调用 Gibberish 入口。
