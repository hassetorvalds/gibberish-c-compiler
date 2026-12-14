# Vendored single-header libraries keep configuration and builds offline.
add_library(cli11 INTERFACE)
add_library(CLI11::CLI11 ALIAS cli11)
target_include_directories(cli11 SYSTEM INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/CLI11")

add_library(nlohmann_json INTERFACE)
add_library(nlohmann_json::nlohmann_json ALIAS nlohmann_json)
target_include_directories(nlohmann_json SYSTEM INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
