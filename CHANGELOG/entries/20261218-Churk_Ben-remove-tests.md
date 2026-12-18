# 移除自动化测试和专用依赖

删除 `tests/` 下的测试程序、用例和输出样本，移除 CTest 配置及仅供词法测试使用的 nlohmann/json。构建不再查找 Python 解释器。首页和开发指南改为演示如何运行求和示例。

`AGENTS.md` 明确禁止为了迎合测试而扭曲实现。

## 兼容性与迁移

`gibc` 和 `gibc_core` 的接口保持不变。构建脚本可移除 `BUILD_TESTING` 选项及 CTest 步骤。复用旧构建目录时，建议重新配置以更新目标列表。

## 验收

- 在空目录执行 `cmake -S . -B <构建目录> -G Ninja` 和 `cmake --build <构建目录> --parallel 6`，MinGW 构建成功。用 `cmake --build <构建目录> --target help` 确认目标列表中没有测试目标。
- 重新配置并构建已有的 MinGW 和 MSVC 构建目录。分别运行 `gibc --tokens examples/sum.gib` 和 `gibc --ast examples/sum.gib`，统一换行符后，三个构建目录的输出均与提交 `4ded638` 中的样本一致。

贡献者为 Churk_Ben，使用 Codex 协助。关联 PR 待补充。
