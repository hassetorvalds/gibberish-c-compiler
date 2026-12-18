#include "ir/generator.hpp"

// TODO 生成 LLVM load、store、br 和 ret，每个基本块以终结指令结束。
// 用目标栈记录最内层循环的 break、continue 目标和退出时需要结束的遍历。
// continue 在 while 中跳到条件，在 loop 中回到循环头，在 for-in 中推进迭代。
