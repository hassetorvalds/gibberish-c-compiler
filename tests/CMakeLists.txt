add_executable(lexer_test test_lexer.cpp)
target_link_libraries(lexer_test PRIVATE gibc_core nlohmann_json::nlohmann_json)
add_test(NAME lexer COMMAND lexer_test "${CMAKE_CURRENT_SOURCE_DIR}/lexer_cases.json")

find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME cli COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/test_cli.py" "$<TARGET_FILE:gibc>")
endif()

add_executable(frontend_test test_frontend.cpp)
target_link_libraries(frontend_test PRIVATE gibc_core)
add_test(NAME frontend COMMAND frontend_test)

add_executable(ast_test test_ast.cpp)
target_link_libraries(ast_test PRIVATE gibc_core)
add_test(NAME ast COMMAND ast_test)

add_executable(parser_test test_parser.cpp)
target_link_libraries(parser_test PRIVATE gibc_core)
add_test(NAME parser COMMAND parser_test)
