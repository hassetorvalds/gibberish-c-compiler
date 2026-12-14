#include "parser/parser.hpp"

// TODO 管理 Token 游标，提供前瞻、匹配、消费和缺失符号的诊断。
// 按 Program 规则检查 int main()、解析函数体，最后要求 EOF。
// main 是标识符，需要同时检查其类型和拼写。
