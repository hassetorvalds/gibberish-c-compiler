#include "parser/parser.hpp"

// TODO 管理 Token 游标，提供前瞻、匹配、消费和缺失符号的诊断。
// 按 Gibberish 的 Program 规则逐项解析 struct、enum、impl 和 fn，最后消费 EOF。
// main 按普通函数名解析，入口签名交给语义分析检查。
