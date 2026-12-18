cmake_minimum_required(VERSION 3.16)
project(GibCC DESCRIPTION "Compiler for the Gibberish language" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_subdirectory(lib)

add_library(gibc_core STATIC
    src/ast/printer.cpp
    src/utils/diagnostic.cpp
    src/utils/utf8.cpp
    src/utils/escape.cpp
    src/parser/token_stream.cpp
    src/parser/parser.cpp
    src/parser/item.cpp
    src/parser/type.cpp
    src/parser/block.cpp
    src/parser/statement.cpp
    src/parser/expression.cpp
    src/parser/primary.cpp
    src/parser/literal.cpp
    src/parser/pattern.cpp
    src/lexer/printer.cpp
    src/lexer/token.cpp
    src/lexer/cursor.cpp
    src/lexer/lexer.cpp
    src/lexer/number.cpp
    src/lexer/literal.cpp
)
target_include_directories(gibc_core PUBLIC include)

add_executable(gibc src/main.cpp)
target_link_libraries(gibc PRIVATE gibc_core CLI11::CLI11)

install(TARGETS gibc RUNTIME DESTINATION bin)
install(FILES LICENSE DESTINATION share/licenses/gibc)
install(FILES lib/CLI11/LICENSE DESTINATION share/licenses/gibc/CLI11)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
