# 仓库内的单头文件依赖支持离线配置和构建。
add_library(cli11 INTERFACE)
add_library(CLI11::CLI11 ALIAS cli11)
target_include_directories(cli11 SYSTEM INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/CLI11")
